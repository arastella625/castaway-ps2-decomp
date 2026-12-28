#include "AptCIH.h"
#include "AptTextFormat.h"
#include "Apt.h"
#include "AptNativeHash.h"
#include "_Apt.h"
#include "StringPool.h"
#include "AptAnimation.h"
#include "AptActionInterpreter.h"
#include "AptLinker.h"

#define APTCIH_CPP APT_SOURCE_DIR "AptCIH.cpp"
// First in the file: how many strings come before it decides which register holds which of its
// two string addresses.
// Takes the instance out of the movie: its load, its focus, its queued actions and its place
// among the buttons.
void AptCIH::Remove()
{
    gpLinker->CancelLoad(this);
    if (gpPool->mFocusButton == this) {
        gpPool->mFocusButton->Release(__PRETTY_FUNCTION__, APTCIH_CPP, 0x7a);
        gpPool->mFocusButton = 0;
    }
    if (gAptActionInterpreter.mShuttingDown)
        ClearCIH(false);
    else
        ClearCIH(true);
    gpPool->GetActionPool()->RemoveActionFor(this);
    gpPool->removeFromBIL(this);
    if (getRefCount() > 1) {
        AptDisplayListState::remove(this);
        if (getZombieState() == 0)
            setIsDefined(false);
    }
    Release(__PRETTY_FUNCTION__, APTCIH_CPP, 0x97);
}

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

void AptCIH::GetMovieclipInfo(AptMovieclipInformation *info)
{
    switch (getVtblIndex()) {
    case 0xc:
        info->mShapes++;
        break;
    case 0xd:
        info->mSprites++;
        break;
    case 0xe:
        info->mButtons++;
        getButtonInst()->mDisplayList.getState()->GetMovieclipInfo(info);
        break;
    case 0xf:
        info->mTexts++;
        break;
    case 0x10:
        info->mStaticTexts++;
        break;
    case 0x11:
        info->mMorphs++;
        break;
    case 0x12:
        info->mAnimations++;
        break;
    }
    if (isSpriteInstBase(false))
        getSpriteInstBase()->mDisplayList.getState()->GetMovieclipInfo(info);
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


void AptCIH::_getBoundingRect(AptRenderingContext *context, AptRect *rect)
{
    if (isLevelInst())
        return;
    AptCharacterInst *inst = getCharacterInst();
    context->pushVertexMatrix();
    context->appendVertexMatrix(&mMatrix);
    if (isSpriteInstBase(false))
        getSpriteInstBase()->mDisplayList._getBoundingRect(context, rect);
    else if (isButtonInst(false))
        getButtonInst()->mDisplayList._getBoundingRect(context, rect);
    else if (isTextInst())
        context->expandBoundingRect(rect, (AptRect *)&getTextInst()->mX1);
    else if (!isMorphInst())
        inst->mCharacter->_getBoundingRect(context, rect, 0);
    context->popVertexMatrix();
}

// One frame on runs that frame's controls. Anything else works out what the frames between
// would have placed (from the start, when going back) and merges that into the display list.
void AptCIH::jumpToFrame(int frame)
{
    AptCharacterSpriteInstBase *inst = getSpriteInstBase();
    if (frame < 0 || frame >= inst->mCharacter->mMovie.mFrameCount)
        return;
    if (frame == inst->mCurrentFrame)
        return;
    if (frame == inst->mCurrentFrame + 1) {
        inst->mCurrentFrame = frame;
        inst->mCharacter->mMovie.doFrameControls(&inst->mDisplayList, this, frame);
    } else {
        AptNativeHash *hash = inst->mNativeHash;
        AptPseudoDisplayList *list = new AptPseudoDisplayList(this);
        bool forward = inst->mCurrentFrame < frame;
        inst->mCurrentFrame = forward ? inst->mCurrentFrame : 0;
        for (; inst->mCurrentFrame <= frame && inst->mCurrentFrame < inst->mCharacter->mMovie.mFrameCount; inst->mCurrentFrame++)
            inst->mCharacter->mMovie.DoTemporaryFrameControls(list, inst->mCurrentFrame);
        inst->mCurrentFrame = frame;
        inst->mDisplayList.mergeState(list, hash, forward);
        delete list;
    }
    inst->field_0x28 = inst->mCurrentFrame;
    inst->mCharacter->mMovie.queueFrameActions(this, inst->mCurrentFrame);
}

// Moves the clip on by a frame, then its children. The clip's first tick also runs its load
// handlers (event 1), later ones enterFrame (2); a whole movie runs both.
void AptCIH::tick()
{
    if (isSpriteInstBase(false)) {
        AptCharacterSpriteInstBase *inst = getSpriteInstBase();
        inst->field_0x28 = 0;
        if (inst->mPlaying) {
            if (inst->mOwnsCharacter == 1)
                inst->mCurrentFrame = 0;
            else
                inst->mCurrentFrame++;
            if (inst->mCurrentFrame == 1 && inst->mCharacter->mMovie.mFrameCount == 1) {
                inst->mCurrentFrame = 0;
            } else if (inst->mCurrentFrame == inst->mCharacter->mMovie.mFrameCount) {
                jumpToFrame(0);
            } else {
                if (inst->mPlaying)
                    inst->mCharacter->mMovie.doFrameControls(&inst->mDisplayList, this, inst->mCurrentFrame);
                if (inst->mPlaying) {
                    inst->field_0x28 = -inst->mCurrentFrame;
                    inst->mCharacter->mMovie.queueFrameActions(this, inst->mCurrentFrame);
                    inst->field_0x28 = inst->mCurrentFrame;
                }
            }
        }
        if (!inst->mFlag24 || isAnimationInst(false)) {
            if (HasEvent(2))
                queueClipEvents(2, gNullInput, 1);
        }
        if (inst->mFlag24) {
            queueClipEvents(1, gNullInput, 1);
            inst->mFlag24 = 0;
        }
        inst->mDisplayList.tick();
    } else if (isButtonInst(false)) {
        getButtonInst()->mDisplayList.tick();
    }
}

void AptCIH::ensureStringAllocated(AptCIH *cih)
{
    AptCharacterTextInst *text = getTextInst();
    AptCharacter *character = text->mCharacter;
    text->UpdateText(cih);
    if (text->mTextFlags & 1)
        return;
    if (text->mString && text->mString != &emptyAssetString)
        gAptFuncs.mUnloadString(text->mString, text->mTextFlags);
    AptCharacterAnimation *movie = &cih->c_cih(false)->mCharacterInst->mCharacter->mOwner->mAnimation;
    if (text->mText.IsEmpty()) {
        text->mString = &emptyAssetString;
        if (text->mAutoSize != 3) {
            text->mX2 = text->mX1 + 4.0f;
            text->mY2 = text->mY1 + 4.0f;
        }
        text->field_0x44 = 0.0f;
        text->field_0x48 = 0.0f;
    } else {
        AptStringParms parms;
        parms.field_0x24 = character->mText.field_0x24;
        parms.field_0x28 = character->mText.field_0x28;
        parms.mAlign = text->field_0x3C;
        parms.mAutoSize = text->mAutoSize;
        parms.mFontSize = text->mFontSize;
        if (text->mFormat && text->mFormat->mColour != -1)
            parms.mColour = text->mFormat->mColour | 0xFF000000;
        else
            parms.mColour = text->field_0x24;
        parms.mScroll = text->mScroll;
        if (text->mFormat && !text->mFormat->mFont.IsEmpty())
            parms.mFont = text->mFormat->mFont.c_str();
        else if (character->mText.mFont >= 0)
            parms.mFont = movie->mCharacters[text->mFont]->mFont.mName;
        else
            parms.mFont = 0;
        parms.mText = text->mText.c_str();
        parms.mX1 = text->mX1;
        parms.mX2 = text->mX2;
        parms.mY1 = text->mY1;
        parms.mY2 = text->mY2;
        parms.mBackgroundColour = text->field_0x30;
        parms.mBorderColour = text->field_0x34;
        parms.mBackground = text->mFlag2;
        parms.mBorder = text->mFlag1;
        parms.mFlags = text->mTextFlags;
        parms.mString = text->mString;
        if (!text->mFormat) {
            parms.mStyle = 0;
            parms.field_0x64 = -1;
            parms.field_0x68 = -1;
            parms.field_0x6C = -1;
        } else {
            if (text->mFormat->mStyle == 2)
                parms.mStyle = 0;
            else
                parms.mStyle = text->mFormat->mStyle;
            parms.field_0x64 = text->mFormat->field_0x14;
            parms.field_0x68 = text->mFormat->field_0x18;
            parms.field_0x6C = text->mFormat->field_0x1C;
        }
        text->mString = gAptFuncs.mLoadString(&parms);
        if (text->mAutoSize != 3) {
            float oldWidth = text->mX2 - text->mX1;
            float width = parms.mX2 - parms.mX1;
            if (text->mAutoSize == 2)
                setProceduralProperty(AptProceduralProperty_X, mMatrix.tx - (width - oldWidth) * 0.5f, true);
            else if (text->mAutoSize == 1)
                setProceduralProperty(AptProceduralProperty_X, mMatrix.tx + oldWidth - width, true);
        }
        text->mX1 = parms.mX1;
        text->mX2 = parms.mX2;
        text->mY1 = parms.mY1;
        text->mY2 = parms.mY2;
        text->mMaxScroll = parms.mMaxScroll;
        if (text->mScroll > text->mMaxScroll)
            text->mScroll = text->mMaxScroll;
        text->field_0x44 = parms.field_0x40;
        text->field_0x48 = parms.field_0x44;
        text->field_0x4C = parms.field_0x20;
    }
    text->mTextFlags = 1;
}
