#include "AptCIH.h"
#include "Apt.h"
#include "AptNativeHash.h"
#include "_Apt.h"
#include "StringPool.h"

#define APTCIH_CPP APT_SOURCE_DIR "AptCIH.cpp"

void AptCIH::PreDestroy()
{
    if (mCharacterInst && mCharacterInst != APT_FREED_CHARACTER_INST)
        mCharacterInst->PreDestroy();
    // The Wii then calls AptValue::PreDestroy, which is empty; the game has no call, so it was
    // inline there (its out-of-line copy is matched in AptValue.cpp).
}

void AptCIH::DestroyGCPointers()
{
    if (mCharacterInst && mCharacterInst != APT_FREED_CHARACTER_INST)
        mCharacterInst->DestroyGCPointers();
    if (mParent)
        mParent->Release(__PRETTY_FUNCTION__, APTCIH_CPP, 0xd0);
    mParent = 0;
    // AptValue::DestroyGCPointers, empty and inlined, as in PreDestroy.
}

// A level's root clip has no members of its own; a freed character has none either.
AptNativeHash *AptCIH::getNativeHash() const
{
    if (isLevelInst())
        return 0;
    if (mCharacterInst && mCharacterInst != APT_FREED_CHARACTER_INST)
        return mCharacterInst->GetNativeHash();
    return 0;
}

AptNativeHash *AptCIH::GetNativeHashVirtual()
{
    return getNativeHash();
}

int AptCIH::ContainsNativeHashVirtual() const
{
    return getNativeHash() != 0;
}

AptValue *AptCIH::objectMemberLookup(AptValue *context, const AptNativeString *name) const
{
    return AptCharacterInst::objectMemberLookup(context, name);
}

int AptCIH::objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value)
{
    return AptCharacterInst::objectMemberSet(context, name, value);
}

// A zombie clip (removed but still referenced) keeps its last reference.
void AptCIH::Release(const char *function, const char *file, int line)
{
    unsigned int count = getRefCount();
    if (getZombieState() != 1 || count != 1)
        AptValue::Release(function, file, line);
}

// The nearest enclosing movie clip, or the level.
AptCIH *AptCIH::getRootAnimation()
{
    AptCIH *cih = this;
    while (!cih->isAnimationInst(false) && !cih->isLevelInst())
        cih = cih->mParent;
    return cih;
}

void AptCIH::decZombieCount()
{
    if (--mZombieCount == 0)
        AptUpdateZombieVector(false);
}

void AptCIH::setHasClass(int hasClass)
{
    mHasClass = hasClass != 0;
}

int AptCIH::getHasClass() const
{
    return mHasClass;
}

void AptCIH::RegisterReferences() const
{
    AptNativeHash *hash = getNativeHash();
    if (mParent)
        sReferenceRegistrationCb(this, mParent, "Parent");
    if (hash)
        hash->RegisterReferences(this);
    if (isSpriteInstBase(false)) {
        AptCharacterSpriteInstBase *sprite = getSpriteInstBase();
        if (sprite)
            sprite->mDisplayList.getState()->RegisterReferences(this);
    }
}

void AptCIH::SetEventHandler(int events)
{
    GetNativeHashVirtual()->SetEventHandler(events);
}

void AptCIH::RemoveEventHandler(int events)
{
    GetNativeHashVirtual()->RemoveEventHandler(events);
}
// Wii: the box starts inside out, so anything _getBoundingRect adds replaces it; if nothing
// did, the box is empty at the origin.
void AptCIH::getBoundingRect(AptRect *rect)
{
    rect->x1 = 1e9f;
    rect->x2 = -1e9f;
    rect->y2 = -1e9f;
    rect->y1 = 1e9f;
    _getBoundingRect(gpRenderingContext, rect);
    if (rect->x1 == 1e9f && rect->x2 == -1e9f && rect->y2 == -1e9f && rect->y1 == 1e9f) {
        rect->x1 = 0.0f;
        rect->x2 = 0.0f;
        rect->y2 = 0.0f;
        rect->y1 = 0.0f;
    }
}

int AptCIH::HasEvent(int events)
{
    AptNativeHash *hash = GetNativeHashVirtual();
    int result = 0;
    if (getSpriteInstBase()->HasClipAction(events)
        || (hash->Get__Proto__() && hash->Get__Proto__()->GetNativeHashVirtual()->HasEventHandler(events))
        || hash->HasEventHandler(events))
        result = 1;
    return result;
}
// The game's square root is a bare sqrt.s. GCC's own sqrtf builtin adds a NaN test and a
// fallback call to sqrtf, so the original must have used inline assembly like this.
static inline float AptSqrt(float x)
{
    float result;
    __asm__("sqrt.s %0,%1" : "=f"(result) : "f"(x));
    return result;
}

// Wii: the length of the matrix's first column. With b and c both zero it returns a as it
// is, sign and all.
float AptCIH::GetVectorLength(const AptMatrix *matrix)
{
    if (matrix->b == 0.0f && matrix->c == 0.0f)
        return matrix->a;
    return AptSqrt(matrix->a * matrix->a + matrix->b * matrix->b);
}

// Wii: a button changing state empties its display list and places every record that shows
// in the new state, with the record's index as its depth.
void AptCIH::gotoState(int state)
{
    AptCharacterButtonInst *button = getButtonInst();
    if (state != button->mState) {
        button->mState = state;
        button->mDisplayList.clear(0);
        for (int i = 0; i < button->mCharacter->mButton.mRecordCount; i++) {
            AptButtonRecord *records = button->mCharacter->mButton.mRecords;
            if (records[i].mStates & button->mState)
                button->mDisplayList.placeObject(0, i, records[i].mCharacter, 0, this, 0, -1,
                                                 &records[i].mCXForm, &records[i].mMatrix, 0, 0.0f, 0);
        }
    }
}
// Wii: for each clip event with no handler yet, look for a child named after it; a child
// found sets the handler bit. Returns whether any of the events in 0x200C0 was found.
int AptCIH::FindAndSetEvents()
{
    int found = 0;
    AptNativeHash *hash = GetNativeHashVirtual();
    for (int i = 0; i < 6; i++) {
        if (!hash->HasEventHandler(_aClipEvents[i].mEvent) && (_aClipEvents[i].mEvent & 0x201C7)) {
            if (findChild(StringPool::GetString(_aClipEvents[i].mName), 0)) {
                hash->SetEventHandler(_aClipEvents[i].mEvent);
                if (_aClipEvents[i].mEvent & 0x200C0)
                    found = 1;
            }
        }
    }
    return found;
}