// Wii: AptDisplayList.cpp, the children a movie clip or button shows, kept as a list in depth
// order under a head instance. In the game's order.
// AptCIH's inline constructor calls the out-of-line EAStringC(), as the game's does.
#define EASTRINGC_DEFER_INLINES
#include "AptCIH.h"
#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"
#include "AptNativeHash.h"
#include "AptActionInterpreter.h"
#include "Apt.h"
#include "_Apt.h"

#define APTDISPLAYLIST_CPP APT_SOURCE_DIR "AptDisplayList.cpp"

AptPseudoDataT::AptPseudoDataT(AptControl *control, int frame, AptCharacter *character)
{
    mFrame = frame;
    mFlags = control->mPlace.mFlags;
    mCharacter = character;
    mClipDepth = control->mPlace.mClipDepth;
    AptControlPlaceObject2 *place = &control->mPlace;
    if (place->mFlags & 4)
        mMatrix = &place->mMatrix;
    else
        mMatrix = 0;
    mCXForm = place->mFlags & 8 ? &place->mCXForm : 0;
    mActions = place->mFlags & 0x80 ? place->mActions : 0;
    mRatio = place->mFlags & 0x10 ? place->mRatio : 0.0f;
}

AptPseudoCIHT::AptPseudoCIHT(AptControl *control, int frame, int depth, AptCharacter *character)
{
    mControl = control;
    mDepth = depth;
    if (control && control->mType == AptControlType_Place)
        mData = new AptPseudoDataT(control, frame, character);
    else
        mData = 0;
    mNext = 0;
    mPrev = 0;
}

void AptPseudoDisplayList::ClearList()
{
    AptPseudoCIHT *item = mHead->mNext;
    while (item) {
        AptPseudoCIHT *next = item->mNext;
        delete item;
        item = next;
    }
}

void AptPseudoDisplayList::FindInst(int depth, AptPseudoCIHT **before, AptPseudoCIHT **found)
{
    AptPseudoCIHT *cur = mHead->mNext;
    AptPseudoCIHT *prev = mHead;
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

void AptPseudoDisplayList::Insert(AptPseudoCIHT *item)
{
    AptPseudoCIHT *before;
    AptPseudoCIHT *found;
    FindInst(item->mDepth, &before, &found);
    if (found) {
        Remove(found);
        FindInst(item->mDepth, &before, &found);
        Insert(before, item);
    } else {
        Insert(before, item);
    }
}

void AptPseudoDisplayList::Insert(AptPseudoCIHT *before, AptPseudoCIHT *item)
{
    item->mNext = before->mNext;
    item->mPrev = before;
    if (item->mNext)
        item->mNext->mPrev = item;
    item->mPrev->mNext = item;
}

void AptPseudoDisplayList::Remove(AptPseudoCIHT *item)
{
    if (item->mPrev)
        item->mPrev->mNext = item->mNext;
    if (item->mNext)
        item->mNext->mPrev = item->mPrev;
    delete item;
}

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

// A byte for each channel, red first, 255 for 1.0.
void _convertToCXForm(AptCXForm *out, AptnCXForm *in)
{
    out->mMul[0] = ((in->mMul & 0xFF000000) >> 24) * (1.0f / 255.0f);
    out->mMul[1] = ((in->mMul & 0xFF0000) >> 16) * (1.0f / 255.0f);
    out->mMul[2] = ((in->mMul & 0xFF00) >> 8) * (1.0f / 255.0f);
    out->mMul[3] = (in->mMul & 0xFF) * (1.0f / 255.0f);
    out->mAdd[0] = ((in->mAdd & 0xFF000000) >> 24) * (1.0f / 255.0f);
    out->mAdd[1] = ((in->mAdd & 0xFF0000) >> 16) * (1.0f / 255.0f);
    out->mAdd[2] = ((in->mAdd & 0xFF00) >> 8) * (1.0f / 255.0f);
    out->mAdd[3] = (in->mAdd & 0xFF) * (1.0f / 255.0f);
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

// Makes the instance and inserts it at depth.
AptCIH *AptDisplayListState::insert(int depth, AptVirtualFunctionTable_Indices type, AptCharacterInst *inst)
{
    AptCIH *cih = new AptCIH(type, inst, 0);
    AptCIH *before;
    AptCIH *found;
    findInst(depth, 0, &before, &found);
    cih->mCharacterInst = inst;
    cih->mDepth = depth;
    return insert(before, cih);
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

AptCIH *AptDisplayList::placeObjectNCXForm(AptCIH *parent, int depth, AptCharacter *character,
                                           const EAStringC *name, AptCIH *owner, int flags,
                                           int clipDepth, AptnCXForm *cxform, AptMatrix *matrix,
                                           AptEventActionSet *actions, float ratio)
{
    if (cxform) {
        AptCXForm converted;
        _convertToCXForm(&converted, cxform);
        return placeObject(parent, depth, character, name, owner, flags, clipDepth, &converted,
                           matrix, actions, ratio, 0);
    }
    return placeObject(parent, depth, character, name, owner, flags, clipDepth, 0, matrix,
                       actions, ratio, 0);
}

// A tag with a character places it; one without moves what is at the depth, or places it when
// nothing is there yet. Script that has moved the clip wins.
AptCIH *AptDisplayList::placeObject(AptControlPlaceObject2 *control, AptCIH *parent)
{
    if (control->mFlags & 2) {
        AptCharacter *character =
            parent->mCharacterInst->mCharacter->mOwner->mAnimation.mCharacters[control->mCharacter];
        EAStringC name;
        const EAStringC *namePtr = 0;
        if (control->mFlags & 0x20) {
            name = EAStringC(control->mName);
            namePtr = &name;
        }
        return placeObjectNCXForm(0, control->mDepth, character, namePtr, parent, 0, control->mClipDepth,
                                  control->mFlags & 8 ? &control->mCXForm : 0,
                                  control->mFlags & 4 ? &control->mMatrix : 0,
                                  control->mFlags & 0x80 ? control->mActions : 0, control->mRatio);
    } else if (control->mFlags & 1) {
        AptCIH *before;
        AptCIH *found;
        mState->findInst(control->mDepth, 0, &before, &found);
        if (!found) {
            AptCharacter *character =
                parent->mCharacterInst->mCharacter->mOwner->mAnimation.mCharacters[control->mCharacter];
            EAStringC name;
            const EAStringC *namePtr = 0;
            if (control->mFlags & 0x20) {
                name = EAStringC(control->mName);
                namePtr = &name;
            }
            return placeObjectNCXForm(0, control->mDepth, character, namePtr, parent, 0, control->mClipDepth,
                                      control->mFlags & 8 ? &control->mCXForm : 0,
                                      control->mFlags & 4 ? &control->mMatrix : 0,
                                      control->mFlags & 0x80 ? control->mActions : 0, control->mRatio);
        }
        if (!found->getASChanged())
            return placeObjectNCXForm(found, 0, 0, 0, parent, 0, -1, control->mFlags & 8 ? &control->mCXForm : 0,
                                      control->mFlags & 4 ? &control->mMatrix : 0,
                                      control->mFlags & 0x80 ? control->mActions : 0, control->mRatio);
    }
    return 0;
}

// The Wii passes no parent here (0) and flags 1.
AptCIH *AptDisplayList::placeObject(AptPseudoCIHT *pseudo, AptCIH *parent)
{
    EAStringC name;
    const EAStringC *namePtr = 0;
    if (pseudo->mControl->mPlace.mFlags & 0x20) {
        name = EAStringC(pseudo->mControl->mPlace.mName);
        namePtr = &name;
    }
    AptPseudoDataT *placement = pseudo->mData;
    AptCIH *cih = placeObjectNCXForm(0, pseudo->mDepth, placement->mCharacter, namePtr, parent, 1,
                                     placement->mClipDepth, placement->mCXForm, placement->mMatrix,
                                     placement->mActions, placement->mRatio);
    cih->mFlags17 = pseudo->mData->mFrame;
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

// Level roots and children whose character's first word is not negative are left out.
void AptDisplayList::_getBoundingRect(AptRenderingContext *context, AptRect *rect)
{
    for (AptCIH *cih = mState->mHead->mNext; cih; cih = cih->mNext) {
        if (!cih->isUndefined() && !cih->isLevelInst() && cih->mCharacterInst->field_0x0 < 0)
            cih->_getBoundingRect(context, rect);
    }
}

void _drawCharacterInst(AptRenderingContext *context, AptCIH *cih, AptMaskRenderOperation operation)
{
    context->pushColourTransform();
    context->appendColourTransform(&cih->mColorTransform);
    context->pushVertexMatrix();
    if (cih->isTextInst())
        cih->ensureStringAllocated(cih->mParent);
    context->appendVertexMatrix(&cih->mMatrix);
    cih->render(context, 0, operation);
    context->popVertexMatrix();
    context->popColourTransform();
}

// The same through the clip stack, on the vector unit.
void _drawCharacterInstOpti(AptRenderingContext *context, AptCIH *cih, AptMaskRenderOperation operation); // 0x3946F0

// NON_MATCHING: 29 of 124 words differ once aligned, all from one cause: the game loads the
// address of m_nStackCount and the entry's size again after each block of vector code, and we
// keep both, the address in s0, which moves cih to s1. Tried: each block in a do-while (0),
// one asm for each load, a memory clobber on the first, the operands in another order.
#ifdef NON_MATCHING
void _drawCharacterInstOpti(AptRenderingContext *context, AptCIH *cih, AptMaskRenderOperation operation)
{
    if (cih->isTextInst())
        cih->ensureStringAllocated(cih->mParent);
    AptMath::ClipEntry *top = AptMath::ClipStackGetTop();
    AptMath::ClipLoad(top);
    AptMath::ClipEntry *entry = AptMath::ClipStackPush();
    AptMath::MatConvert(entry, &cih->mMatrix);
    entry->mMul = *(AptMath::ClipEntry::Colour *)cih->mColorTransform.mMul;
    entry->mAdd = *(AptMath::ClipEntry::Colour *)cih->mColorTransform.mAdd;
    AptMath::ClipConcat(entry);
    cih->render(context, entry, operation);
    AptMath::ClipStackPop();
}
#endif

// Wii: SortedArrayMask, the masks being drawn, the one that ends last first.
class SortedArrayMask {
public:
    AptCIH *mItems[32]; // 0x00
    int mCount;         // 0x80

    SortedArrayMask() { mCount = 0; }
    int getNumElements() { return mCount; }
    AptCIH *getElement(int index) { return mItems[index]; }
    void insert(AptCIH *cih)
    {
        int i = 0;
        while (i < mCount && mItems[i]->getCharacterInst()->field_0x0 >= cih->getCharacterInst()->field_0x0)
            i++;
        for (int j = mCount; j > i; j--)
            mItems[j] = mItems[j - 1];
        mItems[i] = cih;
        mCount++;
    }
    void remove(int index)
    {
        for (; index < mCount - 1; index++)
            mItems[index] = mItems[index + 1];
        mCount--;
    }
};

// A mask (field_0x0 is the depth it masks up to) is drawn once to start it, and again to end it
// before the first child past that depth.
void AptDisplayList::render(AptRenderingContext *context, AptMaskRenderOperation operation)
{
    AptCIH *cih = mState->mHead->mNext;
    SortedArrayMask masks;
    void (*draw)(AptRenderingContext *context, AptCIH *cih, AptMaskRenderOperation operation);
    if (gAptOptFlags & 4)
        draw = _drawCharacterInstOpti;
    else
        draw = _drawCharacterInst;
    while (cih) {
        if (!cih->isUndefined() && !cih->isLevelInst()) {
            if (cih->getCharacterInst()->field_0x0 >= 0) {
                masks.insert(cih);
                draw(context, cih, AptMaskRenderOperation_Begin);
            } else {
                while (masks.getNumElements() > 0 &&
                       masks.getElement(masks.getNumElements() - 1)->mCharacterInst->field_0x0 < cih->mDepth) {
                    draw(context, masks.getElement(masks.getNumElements() - 1), AptMaskRenderOperation_End);
                    masks.remove(masks.getNumElements() - 1);
                }
                draw(context, cih, operation);
            }
        }
        cih = cih->mNext;
    }
    while (masks.getNumElements() > 0) {
        draw(context, masks.getElement(0), AptMaskRenderOperation_End);
        masks.remove(0);
    }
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
                cih->setGCRoot(0);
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

AptCIH *AptDisplayList::AddToDisplayList(AptNativeHash *hash, AptPseudoCIHT *pseudo, AptCIH *parent)
{
    parent->mCharacterInst->mCharacter->mOwner->mAnimation.ExecuteInitActions(parent, pseudo->mControl->mPlace.mCharacter);
    AptCIH *cih = placeObject(pseudo, parent);
    if (!cih->mName.IsEmpty())
        hash->Set(&cih->mName, cih);
    gpPool->mPlaced[gpPool->mPlacedCount] = cih;
    gpPool->mPlaced[gpPool->mPlacedCount]->AddRef(__PRETTY_FUNCTION__, APTDISPLAYLIST_CPP, 0x65c);
    gpPool->mPlacedCount++;
    return cih;
}

// A placement that names a new character replaces the instance; otherwise its colour and
// matrix are applied unless script has changed the clip.
void AptDisplayList::ReplaceDisplyListItem(AptNativeHash *hash, AptCIH *cih, AptPseudoCIHT *pseudo,
                                           AptCIH *parent)
{
    if (pseudo->mData->mCharacter) {
        RemoveFromDisplayList(hash, cih);
        AddToDisplayList(hash, pseudo, parent);
    } else if (!cih->getASChanged()) {
        if (pseudo->mData->mFlags & 8)
            _convertToCXForm(&cih->mColorTransform, pseudo->mData->mCXForm);
        if (pseudo->mData->mFlags & 4)
            cih->mMatrix = *pseudo->mData->mMatrix;
    }
}

void AptDisplayListState::GetMovieclipInfo(AptMovieclipInformation *info)
{
    for (AptCIH *cih = mHead; cih; cih = cih->mNext)
        cih->GetMovieclipInfo(info);
}

// The head is undefined, so every type test on it fails, and is a root for the collector.
AptDisplayListState::AptDisplayListState()
{
    mHead = new AptCIH((AptVirtualFunctionTable_Indices)0x2e, APT_FREED_CHARACTER_INST, 0);
    mHead->setIsDefined(false);
    mHead->setGCRoot(1);
    mHead->AddRef(__PRETTY_FUNCTION__, APTDISPLAYLIST_CPP, 0x886);
    mHead->mDepth = -1;
    mHead->mNext = 0;
    mHead->mPrev = 0;
}

AptDisplayListState::~AptDisplayListState()
{
    mHead->mCharacterInst = 0;
    mHead->ForceDelete();
}
