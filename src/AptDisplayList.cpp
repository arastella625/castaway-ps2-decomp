// Wii: AptDisplayList.cpp, the children a movie clip or button shows, kept as a list in depth
// order under a head instance. In the game's order.
#include "AptCIH.h"
#include "AptNativeHash.h"
#include "AptActionInterpreter.h"
#include "_Apt.h"

#define APTDISPLAYLIST_CPP APT_SOURCE_DIR "AptDisplayList.cpp"

// Both starts read the head twice, next first: written as prev = mHead then prev->mNext, the
// game's copy of the head in $v0 goes and the second start shares the first's load.
void AptDisplayListState::findInst(int depth, const EAStringC *name, AptCIH **before, AptCIH **found)
{
    AptCIH *cur = mHead->mNext;
    AptCIH *prev = mHead;
    if (name) {
        for (; cur; prev = cur, cur = cur->mNext) {
            if (cur->isUndefined() && name->EqualInline(cur->mName)) {
                *found = cur;
                *before = prev;
                return;
            }
        }
    }
    cur = mHead->mNext;
    prev = mHead;
    while (cur && cur->mDepth < depth) {
        prev = cur;
        cur = cur->mNext;
    }
    if (cur && cur->mDepth == depth)
        *found = cur;
    else
        *found = 0;
    *before = prev;
}

void AptDisplayListState::RegisterReferences(const AptValue *owner) const
{
    for (AptCIH *cih = mHead; cih; cih = cih->mNext)
        AptValue::sReferenceRegistrationCb(owner, cih, "AptDisplayListState::DisplayListItem");
}

AptCIH *AptDisplayListState::insert(AptCIH *after, AptCIH *cih)
{
    // The Wii asserts a sprite or button here; only the tests are left.
    if (cih->isSpriteInstBase(false) || cih->isButtonInst(false)) {
    }
    cih->mNext = after->mNext;
    cih->mPrev = after;
    cih->AddRef(__PRETTY_FUNCTION__, APTDISPLAYLIST_CPP, 0x1dd);
    if (cih->mNext)
        cih->mNext->mPrev = cih;
    cih->mPrev->mNext = cih;
    return cih;
}

AptCIH *AptDisplayListState::insert(int depth, AptCIH *cih)
{
    AptCIH *before;
    AptCIH *found;
    findInst(depth, 0, &before, &found);
    AptCIH *result = insert(before, cih);
    result->mDepth = depth;
    return result;
}

AptCIH *AptDisplayListState::remove(AptCIH *cih)
{
    if (cih->mPrev)
        cih->mPrev->mNext = cih->mNext;
    if (cih->mNext)
        cih->mNext->mPrev = cih->mPrev;
    cih->mPrev = 0;
    cih->mNext = 0;
    return cih;
}

void AptDisplayList::removeObject(AptCIH *cih)
{
    if (cih && !cih->isUndefined()) {
        if (cih->mParent) {
            AptNativeHash *hash = cih->mParent->GetNativeHashVirtual();
            if (!cih->mName.IsEmpty() && hash) {
                if (hash->Lookup(&cih->mName) == cih)
                    hash->Unset(&cih->mName);
            }
        }
        AptDisplayListState::remove(cih);
        cih->Remove();
    }
}

void AptDisplayList::removeObject(int depth)
{
    AptCIH *before;
    AptCIH *found;
    mState->findInst(depth, 0, &before, &found);
    removeObject(found);
}

void AptDisplayList::removeObject(AptControlRemoveObject2 *control)
{
    removeObject(control->mDepth);
}

void AptDisplayList::removeClonedObject(AptCIH *cih)
{
    AptCIH *before = 0;
    AptCIH *found = 0;
    mState->findInst(cih->mDepth, 0, &before, &found);
    removeObject(found);
}

AptDisplayList::AptDisplayList()
{
    mState = new AptDisplayListState;
}

AptDisplayList::~AptDisplayList()
{
    clear(false);
    if (mState)
        delete mState;
}

// Only sprites, clips and buttons are ticked.
void AptDisplayList::tick()
{
    for (AptCIH *cih = mState->mHead->mNext; cih; cih = cih->mNext) {
        if (cih->isSpriteInstBase(false) || cih->isButtonInst(false))
            cih->tick();
    }
}

// Each child is held while it is removed; keepPersistent instead clears it for good (the Wii's
// argument name is unknown). Values waiting for release go once the interpreter's stack is
// empty.
void AptDisplayList::clear(bool keepPersistent)
{
    if (mState) {
        AptCIH *cih = mState->mHead->mNext;
        while (cih) {
            AptCIH *next = cih->mNext;
            cih->AddRef(__PRETTY_FUNCTION__, APTDISPLAYLIST_CPP, 0x5e4);
            removeObject(cih);
            if (keepPersistent) {
                cih->setGCRootInline(0);
                cih->ClearCIH(true);
            }
            // The stack's size as a field against 0: through GetSize with ! the two globals'
            // high halves swap saved registers.
            if (gpValuesToRelease->GetNumValues() && gAptActionInterpreter.mStack.mSize == 0)
                gpValuesToRelease->ReleaseValues();
            cih->Release(__PRETTY_FUNCTION__, APTDISPLAYLIST_CPP, 0x5f2);
            cih = next;
        }
    }
}

void AptDisplayList::PreDestroy()
{
    clear(false);
    if (mState)
        delete mState;
    mState = 0;
}

AptDisplayListState *AptDisplayList::getState()
{
    return mState;
}

void AptDisplayList::RemoveFromDisplayList(AptNativeHash *hash, AptCIH *cih)
{
    removeObject(cih);
}

#ifdef NON_MATCHING
// 18 of 19 words: the build pads the loop (jal, its delay slot, lw, bnez) with one nop before
// the branch, and the game has none. HANDOFF's short-loop entry says the game's 24 loops
// shorter than six instructions are all in library code (0x350000 to 0x3A0000 and above
// 0x470000), built with other tools; Apt is in that range. The source has the game's shape;
// what is missing is a rule in tools/asm_filter.py for that range, which is the owner's call.
void AptDisplayListState::GetMovieclipInfo(AptMovieclipInformation *info)
{
    for (AptCIH *cih = mHead; cih; cih = cih->mNext)
        cih->GetMovieclipInfo(info);
}
#endif

AptDisplayListState::~AptDisplayListState()
{
    mHead->mCharacterInst = 0;
    mHead->ForceDelete();
}
