// Wii: AptAnimation.cpp, movies and the running movie's queues. In the game's order.
#include "AptActionInterpreter.h"
#include "AptCIH.h"
#include "AptScriptFunctionBase.h"
#include "AptAnimation.h"
#include "_Apt.h"
#include "AptFile.h"
#include "Apt.h"

#define APTANIMATION_CPP APT_SOURCE_DIR "AptAnimation.cpp"

extern "C" int strcmp(const char *a, const char *b);              // 0x47C808
extern "C" char *strstr(const char *text, const char *part);      // 0x47E0A8

int AptCharacterAnimation::IsImport(int character)
{
    for (int i = 0; i < mImportCount; i++) {
        if (mImports[i].mCharacter == character)
            return i;
    }
    return -1;
}

#define UNFIX(type, pointer)                         \
    if (pointer)                                     \
    (pointer) = (type)((int)(pointer) - (int)data)
// A character's index, in the pointer to it.
#define UNMAP(character) ((AptCharacter *)UnmapCharacter(character))

#ifdef NON_MATCHING
// 462 of 493 words aligned (ours has 489): the game keeps -1, 4 and 8 in saved registers across
// the character loop. Matches when the compiler gets -mvu0-use-vf0-vf31, which lets it move
// more constants out of loops.
void AptCharacterAnimation::Unresolve(void *data)
{
    int i;
    field_0x30 = 0;
    for (i = 0; i < mCharacterCount; i++) {
        if (mCharacters[i] && IsImport(i) == -1) {
            switch (mCharacters[i]->mType) {
            case 8:
                mCharacters[i]->mMorph.mStart = UNMAP(mCharacters[i]->mMorph.mStart);
                mCharacters[i]->mMorph.mEnd = UNMAP(mCharacters[i]->mMorph.mEnd);
                break;
            case 4: {
                AptCharacter **sounds = mCharacters[i]->mButton.mSounds;
                if (sounds) {
                    if (sounds[1])
                        sounds[1] = UNMAP(sounds[1]);
                    if (sounds[3])
                        sounds[3] = UNMAP(sounds[3]);
                    if (sounds[0])
                        sounds[0] = UNMAP(sounds[0]);
                    if (sounds[2])
                        sounds[2] = UNMAP(sounds[2]);
                }
                UNFIX(AptCharacter **, mCharacters[i]->mButton.mSounds);
                break;
            }
            }
        }
    }

    for (i = 0; i < mCharacterCount; i++) {
        if (mCharacters[i] && IsImport(i) == -1) {
            switch (mCharacters[i]->mType) {
            case 1:
                gAptFuncs.mUnloadShape(mCharacters[i]->mShape.mShape);
                mCharacters[i]->mShape.mShape = (void *)i;
                break;
            case 4:
                UNFIX(void *, mCharacters[i]->mButton.field_0x1C);
                UNFIX(void *, mCharacters[i]->mButton.field_0x20);
                for (int j = 0; j < mCharacters[i]->mButton.mRecordCount; j++)
                    mCharacters[i]->mButton.mRecords[j].mCharacter =
                        UNMAP(mCharacters[i]->mButton.mRecords[j].mCharacter);
                UNFIX(AptButtonRecord *, mCharacters[i]->mButton.mRecords);
                for (int j = 0; j < mCharacters[i]->mButton.mActionCount; j++) {
                    AptActionInterpreter::unresolveStream(mCharacters[i]->mButton.mActions[j].mStream,
                                                          (unsigned char *)data, &field_0x30);
                    UNFIX(unsigned char *, mCharacters[i]->mButton.mActions[j].mStream);
                }
                UNFIX(AptButtonAction *, mCharacters[i]->mButton.mActions);
                break;
            case 3:
                UNFIX(const char *, mCharacters[i]->mFont.mName);
                for (int j = 0; j < mCharacters[i]->mFont.mGlyphCount; j++)
                    mCharacters[i]->mFont.mGlyphs[j] = UNMAP(mCharacters[i]->mFont.mGlyphs[j]);
                UNFIX(AptCharacter **, mCharacters[i]->mFont.mGlyphs);
                break;
            case 6:
                gAptFuncs.mUnloadSound(mCharacters[i]->mSound);
                mCharacters[i]->mSound = (void *)i;
                break;
            case 2:
                UNFIX(const char *, mCharacters[i]->mText.mText);
                UNFIX(const char *, mCharacters[i]->mText.mVariable);
                break;
            case 7:
                gAptFuncs.mUnloadBitmap(mCharacters[i]->mBitmap);
                mCharacters[i]->mBitmap = (void *)i;
                break;
            case 5:
            case 9:
                mCharacters[i]->mMovie.unresolve((unsigned char *)data, &field_0x30);
                break;
            case 10:
                for (int j = 0; j < mCharacters[i]->mStaticText.mRecordCount; j++)
                    UNFIX(void *, mCharacters[i]->mStaticText.mRecords[j].field_0x34);
                UNFIX(AptStaticTextRecord *, mCharacters[i]->mStaticText.mRecords);
                break;
            case 8:
                break;
            }
        }
    }

    for (i = 0; i < mImportCount; i++) {
        mImports[i].mFile = AptSharedPtr<AptFile>(0);
        mCharacters[mImports[i].mCharacter] = 0;
    }
    for (i = 0; i < mCharacterCount; i++) {
        if (mCharacters[i]) {
            mCharacters[i]->mOwner = (AptCharacter *)0x09876543;
            UNFIX(AptCharacter *, mCharacters[i]);
        }
    }
    UNFIX(AptCharacter **, mCharacters);
    for (i = 0; i < mImportCount; i++) {
        UNFIX(const char *, mImports[i].mMovie);
        UNFIX(const char *, mImports[i].mName);
    }
    for (i = 0; i < mExportCount; i++) {
        UNFIX(const char *, mExports[i].mName);
        if (mExports[i].mCharacter < 0)
            mExports[i].mCharacter = -mExports[i].mCharacter;
    }
    UNFIX(Import *, mImports);
    UNFIX(Export *, mExports);
    field_0x30 = 0;
}
#endif

AptCharacterAnimationInst::AptCharacterAnimationInst(AptSharedPtr<AptFile> file)
{
    mLeftoverTime = 0;
    mFile = file;
    mCharacter = file->GetMainCharacter();
}

AptCharacterAnimationInst::~AptCharacterAnimationInst()
{
}

int AptCharacterAnimationInst::getSwfVersion()
{
    const char *data = (const char *)mFile->GetAptData();
    return data[8] == ':' ? data[9] - '0' : 6;
}

void AptCharacterAnimationInst::PreDestroy()
{
    mDisplayList.clear(false);
}

inline AptCharacter *AptFile::FindExport(const char *name)
{
    for (int i = 0; i < mMovie->mAnimation.mExportCount; i++) {
        if (strcmp(name, mMovie->mAnimation.mExports[i].mName) == 0)
            return mMovie->mAnimation.mCharacters[mMovie->mAnimation.mExports[i].mCharacter];
    }
    return 0;
}

// The pointer to a character, from its index.
#define MAP(index) (mCharacters[(int)(index)])

void AptCharacterAnimation::Link(AptCharacter *movie, void *handle)
{
    int i;
    for (i = 0; i < mImportCount; i++)
        mCharacters[mImports[i].mCharacter] = mImports[i].mFile->FindExport(mImports[i].mName);

    for (i = 0; i < mCharacterCount; i++) {
        if (mCharacters[i]) {
            switch (mCharacters[i]->mType) {
            case 7:
                gAptFuncs.mLinkBitmap(handle, i, mCharacters[i]->mBitmap);
                break;
            case 8:
                mCharacters[i]->mMorph.mStart = MAP(mCharacters[i]->mMorph.mStart);
                mCharacters[i]->mMorph.mEnd = MAP(mCharacters[i]->mMorph.mEnd);
                break;
            case 4: {
                for (int j = 0; j < mCharacters[i]->mButton.mRecordCount; j++)
                    mCharacters[i]->mButton.mRecords[j].mCharacter =
                        MAP(mCharacters[i]->mButton.mRecords[j].mCharacter);
                AptCharacter **sounds = mCharacters[i]->mButton.mSounds;
                if (sounds) {
                    if (sounds[1])
                        sounds[1] = MAP(sounds[1]);
                    if (sounds[3])
                        sounds[3] = MAP(sounds[3]);
                    if (sounds[0])
                        sounds[0] = MAP(sounds[0]);
                    if (sounds[2])
                        sounds[2] = MAP(sounds[2]);
                }
                break;
            }
            case 3:
                for (int j = 0; j < mCharacters[i]->mFont.mGlyphCount; j++)
                    mCharacters[i]->mFont.mGlyphs[j] = MAP(mCharacters[i]->mFont.mGlyphs[j]);
                break;
            }
        }
    }
}

AptAnimationPoolData::AptAnimationPoolData(const AptInitParmsT &parms)
    : mButtonSet(parms.mButtonSetSize), mKeyListeners(parms.mKeyListenerCount), mInputSet(parms.mInputSetSize)
{
    mMaxNewInsts = parms.mMaxNewInsts;
    mMaxIntervalTimers = parms.mMaxIntervalTimers;
    mMaxInputs = parms.mMaxInputs;
    mMaxButtons = parms.mMaxButtons;
    mPlaced = (AptCIH **)gpNonGCPoolManager->Allocate(mMaxNewInsts * sizeof(AptCIH *));
    mActionQueue = new AptActionQueueC(parms.mActionQueueSize);
    if (mMaxButtons == 0)
        mButtons = 0;
    else
        mButtons = new ButtonHitTestRecord[mMaxButtons];
    mTimers = new AptIntervalTimer[mMaxIntervalTimers];
    mInputs = (unsigned int *)gpNonGCPoolManager->Allocate(mMaxInputs * sizeof(unsigned int));
    mPlacedCount = 0;
    mInputCount = 0;
    mFocusButton = 0;
    field_0x68 = 0;
    mButtonCount = 0;
    mMouseX = 0;
    mMouseY = 0;
    mTimerCount = 0;
    mInputMask = 0;
    mDragged = gpUndefinedValue;
    field_0x58 = gpUndefinedValue;
    field_0x5C = gpUndefinedValue;
    field_0x60 = gpUndefinedValue;
}

AptAnimationPoolData::~AptAnimationPoolData()
{
    gpNonGCPoolManager->Deallocate(mInputs, mMaxInputs * sizeof(unsigned int));
    delete[] mTimers;
    if (mButtons)
        delete[] mButtons;
    gpNonGCPoolManager->Deallocate(mPlaced, mMaxNewInsts * sizeof(AptCIH *));
    delete mActionQueue;
}

void AptAnimationPoolData::PreDestroy()
{
    int left = mButtonSet.mCount;
    int i;
    for (i = 0; i < mButtonSet.capacity(); i++) {
        if (mButtonSet.mValues[i]) {
            mButtonSet.remove(mButtonSet.mValues[i]);
            if (--left == 0)
                break;
        }
    }
    for (i = 0; i < gpPool->GetMaxIntervalTimers(); i++) {
        if (mTimers[i].mId) {
            mTimers[i].mFunction->Release(__PRETTY_FUNCTION__, APTANIMATION_CPP, 0x2e8);
            for (int j = 0; j < mTimers[i].mParams.size(); j++)
                mTimers[i].cleanParams();
            mTimers[i].mId = 0;
            mTimerCount--;
        }
    }
    for (i = 0; i < mKeyListeners.capacity(); i++) {
        if (mKeyListeners.mValues[i]) {
            mKeyListeners.mValues[i]->Release(__PRETTY_FUNCTION__, APTANIMATION_CPP, 0x2f9);
            mKeyListeners.mValues[i] = 0;
        }
    }
    clearBIL();
    mDisplayList.PreDestroy();
}

// Calls the functions of the timers that ran out. A timer goes once its clip has.
void AptAnimationPoolData::tickIntervalTimers(int milliseconds)
{
    int left = mTimerCount;
    for (int i = 0; i < gpPool->GetMaxIntervalTimers(); i++) {
        if (mTimers[i].mId) {
            mTimers[i].mRemaining -= milliseconds;
            if (mTimers[i].mRemaining < 0.0f) {
                AptValue *function = mTimers[i].mFunction;
                AptCIH *cih;
                if (function->isScriptFunction())
                    cih = function->c_scriptfunction()->mCIH;
                else
                    cih = 0;
                if (function && (function->isNativeFunction() || (cih && !cih->isUndefined() && !cih->isLevelInst()))) {
                    AptValue *thisValue = mTimers[i].mThis != gpUndefinedValue ? mTimers[i].mThis : cih;
                    int count = mTimers[i].mParams.size();
                    AptActionSetup setup;
                    void *base = gAptActionInterpreter.PrepareForExecution(&setup);
                    for (int j = 0; j < count; j++)
                        gAptActionInterpreter.stackPush(mTimers[i].mParams.at(j));
                    gAptActionInterpreter.callFunction(thisValue, function, count);
                    gAptActionInterpreter.CleanupAfterExecution(base, &setup);
                    gAptActionInterpreter.mStack.Pop(gAptActionInterpreter.mStack.GetSize());
                    mTimers[i].mRemaining += mTimers[i].mInterval;
                } else {
                    mTimers[i].mFunction->Release(__PRETTY_FUNCTION__, APTANIMATION_CPP, 0x38b);
                    mTimers[i].cleanParams();
                    mTimers[i].mId = 0;
                    mTimerCount--;
                }
            }
            if (--left == 0)
                break;
        }
    }
}

#ifdef NON_MATCHING
// 88 of 96 words aligned: the game keeps the -1 that mCurrentFrame is compared with in $fp for
// the whole loop, ours keeps the button's type, 0xE. Matches with -mvu0-use-vf0-vf31, as Unresolve does.
void AptAnimationPoolData::_tickNewInsts()
{
    for (int i = 0; i < mPlacedCount; i++) {
        if (mPlaced[i]->isButtonInst(false)) {
            if (mPlaced[i]->getButtonInst()->mState == 0)
                mPlaced[i]->gotoState(1);
        } else if (mPlaced[i]->isSpriteInst(false)) {
            if (mPlaced[i]->getSpriteInstBase()->mCurrentFrame == -1)
                mPlaced[i]->tick();
        }
        mPlaced[i]->Release(__PRETTY_FUNCTION__, APTANIMATION_CPP, 0x3b1);
    }
    mPlacedCount = 0;
}
#endif

#ifdef NON_MATCHING
// 212 of 216 words aligned: the entry's type is in $v1 and the 2 in $v0, the game's are in $v0
// and $a0. Matches with -mvu0-use-vf0-vf31, as Unresolve does.
void AptAnimationPoolData::runActions()
{
    AptActionQueueC *queue = GetActionPool();
    AptActionQueueC::AptActionPool *item = queue->GetFirstItem();
    while (!queue->IsLastItem(item)) {
        queue->SetCurItem(item);
        if (item->mType == 1) {
            gAptActionInterpreter.mInput.mPacked = item->mInput;
            if (!item->mAction.mCIH->isUndefined() && !item->mAction.mCIH->isLevelInst() &&
                (item->mAction.mFrame >= 0 || !item->mAction.mCIH->mCharacterInst ||
                 -item->mAction.mFrame == item->mAction.mCIH->getSpriteInstBase()->mCurrentFrame)) {
                AptActionSetup setup;
                void *base = gAptActionInterpreter.PrepareForExecution(&setup);
                AptCharacterInst *animation =
                    item->mAction.mCIH ? item->mAction.mCIH->getRootAnimation()->getAnimationInst() : 0;
                gAptActionInterpreter.runStream(item->mAction.mBlock->mStream, item->mAction.mCIH, -1, animation);
                gAptActionInterpreter.CleanupAfterExecution(base, &setup);
                _tickNewInsts();
            }
        } else if (item->mType == 2) {
            gAptActionInterpreter.mInput.mPacked = item->mInput;
            gAptActionInterpreter.mContexts.push(item->mCall.mContext);
            AptActionSetup setup;
            void *base = gAptActionInterpreter.PrepareForExecution(&setup);
            gAptActionInterpreter.callFunction(item->mCall.mContext, item->mCall.mFunction,
                                               item->mCall.mArgumentCount);
            gAptActionInterpreter.CleanupAfterExecution(base, &setup);
            gAptActionInterpreter.mContexts.pop();
            gAptActionInterpreter.mStack.Pop();
        }
        if (gAptActionInterpreter.mStack.GetSize() > 0)
            gAptActionInterpreter.stackPop();
        if (queue->IsLastItemOrBeyond(item))
            break;
        item = queue->GetNextItem(item);
    }
    _tickNewInsts();
    queue->ClearActions();
}
#endif

// An input like the last one is dropped.
void AptAnimationPoolData::addInput(unsigned int input)
{
    if (mInputCount < mMaxInputs) {
        if (mInputCount <= 0 || mInputs[mInputCount - 1] != input) {
            mInputs[mInputCount] = input;
            mInputCount++;
            if (gbSavedInputsEnabled) {
                AptSavedInputRecord record;
                record.mTick = gnCurTick;
                record.mType = input;
                gAptFuncs.mSaveInput(&record, 8);
            }
        }
    }
}

// Packed as AptInputEvent reads it back; bit 0 is the key being down.
void AptAnimationPoolData::addInput(AptInputType type, AptInputState state, AptInputController controller)
{
    unsigned int packed = ((state & 0x7f) << 10) | 1;
    addInput((type << 17) | packed | ((controller & 0xff) << 2));
}

#ifdef NON_MATCHING
// 103 of 116 words aligned, the rest mostly $s6 and $s7 swapped.
// Matches with -mvu0-use-vf0-vf31, as Unresolve does.
// Stops the timers whose functions belong to a clip, or to none that still has an instance.
void AptAnimationPoolData::removeTimerFunctions(AptCIH *cih)
{
    int left = mTimerCount;
    if (left == 0)
        return;
    for (int i = 0; i < gpPool->GetMaxIntervalTimers(); i++) {
        if (mTimers[i].mId) {
            if (cih->getCharacterInst() && mTimers[i].mFunction->isScriptFunction()) {
                if (!mTimers[i].mFunction->c_scriptfunction()->mCIH->mCharacterInst ||
                    mTimers[i].mFunction->c_scriptfunction()->mCIH->getCharacterInst() == cih->getCharacterInst()) {
                    mTimers[i].mFunction->Release(__PRETTY_FUNCTION__, APTANIMATION_CPP, 0x4ff);
                    mTimers[i].cleanParams();
                    mTimers[i].mId = 0;
                    mTimerCount--;
                }
            }
            if (--left == 0)
                break;
        }
    }
}
#endif

void AptAnimationPoolData::clearBIL()
{
    for (int i = 0; i < mButtonCount; i++)
        mButtons[i].mButton->Release(__PRETTY_FUNCTION__, APTANIMATION_CPP, 0x514);
    mButtonCount = 0;
}

void AptAnimationPoolData::appendButtonToBIL(AptCIH *cih, AptMatrix *matrix)
{
    mButtons[mButtonCount].mButton = cih;
    cih->AddRef(__PRETTY_FUNCTION__, APTANIMATION_CPP, 0x51c);
    mButtons[mButtonCount].mMatrix = *matrix;
    mButtonCount++;
}

void AptAnimationPoolData::removeFromBIL(AptCIH *cih)
{
    for (int i = 0; i <= mButtonCount - 1; i++) {
        if (cih == mButtons[i].mButton) {
            cih->Release(__PRETTY_FUNCTION__, APTANIMATION_CPP, 0x528);
            memmove(&mButtons[i], &mButtons[i + 1], (mButtonCount - i) * sizeof(ButtonHitTestRecord));
            mButtonCount--;
        }
    }
}

#ifdef NON_MATCHING
// Not compared: the loop is five instructions and the game's assembler left it unpadded, and
// tools/asm_filter.py refuses it, because its branch out ends outside .set noreorder.
int AptAnimationPoolData::isInputMasked(AptCIH *cih)
{
    if (!mInputMask)
        return 0;
    for (; cih; cih = cih->mParent) {
        if (cih == mInputMask)
            return 0;
    }
    return 1;
}
#endif

int AptCharacterAnimation::GetIDFromImportFile(int import)
{
    AptCharacter *movie = mImports[import].mFile.Get()->GetMainCharacter();
    for (int i = 0; i < movie->mAnimation.mExportCount; i++) {
        if (strcmp(mImports[import].mName, movie->mAnimation.mExports[i].mName) == 0)
            return movie->mAnimation.mExports[i].mCharacter;
    }
    return -1;
}

// Runs the init actions a character needs before it is placed: those of the sprites its first
// frame places, then its own. An imported character's are in its own movie.
void AptCharacterAnimation::ExecuteInitActions(AptCIH *cih, int character)
{
    AptCharacterAnimation *animation = this;
    AptMovie *movie = &cih->getSpriteInstBase()->mCharacter->mMovie;
    int import = IsImport(character);
    if (import != -1) {
        character = GetIDFromImportFile(import);
        if (character != -1) {
            animation = &mImports[import].mFile.Get()->GetMainCharacter()->mAnimation;
            movie = &animation->mCharacters[character]->mMovie;
        }
    }
    if (movie->mFrameCount > 0) {
        for (int i = 0; i < movie->mFrames->mControlCount; i++) {
            AptControl *control = movie->mFrames->mControls[i];
            if (control->mType == 3 && control->mPlace.mCharacter != -1)
                animation->ExecuteInitAction(cih, control->mPlace.mCharacter);
        }
    }
    if (character != -1)
        animation->ExecuteInitAction(cih, character);
}

void AptCharacterAnimation::ExecuteInitAction(AptCIH *cih, int character)
{
    for (int i = 0; i < mFrames->mControlCount; i++) {
        AptControl *control = mFrames->mControls[i];
        if (control->mType == 8 && control->mInit.mSprite == character) {
            ExportClassDefinitionAssets(cih);
            AptActionSetup setup;
            void *base = gAptActionInterpreter.PrepareForExecution(&setup);
            AptCharacterInst *animation = cih ? cih->getRootAnimation()->getAnimationInst() : 0;
            gAptActionInterpreter.runStream(mFrames->mControls[i]->mInit.mActions, cih, -1, animation);
            gAptActionInterpreter.CleanupAfterExecution(base, &setup);
            control->mInit.mSprite = -control->mInit.mSprite;
            break;
        }
    }
}

#ifdef NON_MATCHING
// 81 of 106 words aligned (ours has 103): the game loads the high half of the interpreter's
// address twice before the loops, for PrepareForExecution and for the later calls, and keeps
// one in $s7. Matches with -mvu0-use-vf0-vf31, as Unresolve does.
// The classes the movie exports ("__Packages." and the name) are sprites whose init actions
// define them. A negated export has run.
void AptCharacterAnimation::ExportClassDefinitionAssets(AptCIH *cih)
{
    for (int i = 0; i < mExportCount; i++) {
        if (mExports[i].mCharacter < 0)
            return;
        if (strstr(mExports[i].mName, "__Packages.")) {
            int character = mExports[i].mCharacter;
            for (int j = 0; j < mFrames->mControlCount; j++) {
                AptControl *control = mFrames->mControls[j];
                if (control->mType == 8 && control->mInit.mSprite == character) {
                    AptActionSetup setup;
                    void *base = gAptActionInterpreter.PrepareForExecution(&setup);
                    AptCharacterInst *animation = cih ? cih->getRootAnimation()->getAnimationInst() : 0;
                    gAptActionInterpreter.runStream(mFrames->mControls[j]->mInit.mActions, cih, -1, animation);
                    gAptActionInterpreter.CleanupAfterExecution(base, &setup);
                    break;
                }
            }
            mExports[i].mCharacter = -mExports[i].mCharacter;
        }
    }
}
#endif

#ifdef NON_MATCHING
// 185 of 191 words aligned: $s0 and $s2, the counter and the offset of the button loop, are
// swapped. Six shapes tried.
void AptAnimationPoolData::RegisterReferences()
{
    if (mFocusButton)
        AptValue::sReferenceRegistrationCb(0, mFocusButton, "AptAnimationPoolData::pFocusButton");
    if (mInputMask)
        AptValue::sReferenceRegistrationCb(0, mInputMask, "AptAnimationPoolData::pInputMask");
    for (int i = 0; i < mPlacedCount; i++)
        AptValue::sReferenceRegistrationCb(0, mPlaced[i], "AptAnimationPoolData::apNewInsts");
    for (int i = 0; i < mButtonCount; i++)
        AptValue::sReferenceRegistrationCb(0, mButtons[i].mButton, "AptAnimationPoolData::aButtonInstanceList[i].pCIH");
    int mButtonSetCapacity = mButtonSet.capacity();
    for (int i = 0; i < mButtonSetCapacity; i++) {
        if (mButtonSet.mValues[i])
            AptValue::sReferenceRegistrationCb(0, mButtonSet.mValues[i], "AptAnimationPoolData::buttonSet.aElements");
    }
    int mKeyListenersCapacity = mKeyListeners.capacity();
    for (int i = 0; i < mKeyListenersCapacity; i++) {
        if (mKeyListeners.mValues[i])
            AptValue::sReferenceRegistrationCb(0, mKeyListeners.mValues[i], "AptAnimationPoolData::listenerSet.aElements");
    }
    int mInputSetCapacity = mInputSet.capacity();
    for (int i = 0; i < mInputSetCapacity; i++) {
        if (mInputSet.mValues[i])
            AptValue::sReferenceRegistrationCb(0, mInputSet.mValues[i], "AptAnimationPoolData::inputSet.aElements");
    }
    if (mDisplayList.mState)
        mDisplayList.mState->RegisterReferences(0);
    mActionQueue->RegisterReferences();
    for (int i = 0; i < mMaxIntervalTimers; i++) {
        if (mTimers[i].mId) {
            AptValue::sReferenceRegistrationCb(0, mTimers[i].mFunction, "AptAnimationPoolData::aIntervalTimers[i].pCBFunction");
            int count = mTimers[i].mParams.size();
            for (int j = 0; j < count; j++)
                AptValue::sReferenceRegistrationCb(0, mTimers[i].mParams.at(j), "AptAnimationPoolData::aIntervalTimers[i].pParams");
        }
    }
}
#endif

void AptActionQueueC::ClearActions()
{
    AptActionPool *item = GetFirstItem();
    while (!IsLastItem(item)) {
        if (item->mType == 1) {
            item->mAction.mCIH->Release(__PRETTY_FUNCTION__, APTANIMATION_CPP, 0x677);
        } else if (item->mType == 2) {
            item->mCall.mContext->Release(__PRETTY_FUNCTION__, APTANIMATION_CPP, 0x67b);
            item->mCall.mFunction->Release(__PRETTY_FUNCTION__, APTANIMATION_CPP, 0x67c);
        }
        item->mType = 0;
        item = GetNextItem(item);
    }
    mLast = mPool;
    mFirst = mPool;
}

// All four do nothing when the ring is full.
void AptActionQueueC::AddActionBack(AptActionBlock *block, AptCIH *cih, unsigned int input)
{
    AptActionPool *next = IncrementDequeLocation(mLast);
    if (next != mFirst) {
        mLast->mType = 1;
        mLast->mAction.mFrame = cih->getSpriteInstBase()->field_0x28;
        mLast->mAction.mBlock = block;
        mLast->mAction.mCIH = cih;
        cih->AddRef(__PRETTY_FUNCTION__, APTANIMATION_CPP, 0x6ab);
        mLast->mInput = input;
        mLast = next;
    }
}

void AptActionQueueC::AddActionFront(AptActionBlock *block, AptCIH *cih, unsigned int input)
{
    AptActionPool *previous = DecrementDequeLocation(mFirst);
    if (previous != mLast) {
        mFirst = previous;
        mFirst->mAction.mFrame = cih->getSpriteInstBase()->field_0x28;
        mFirst->mType = 1;
        mFirst->mAction.mBlock = block;
        mFirst->mAction.mCIH = cih;
        cih->AddRef(__PRETTY_FUNCTION__, APTANIMATION_CPP, 0x6df);
        mFirst->mInput = input;
    }
}

void AptActionQueueC::AddFunctionBack(AptCIH *context, AptValue *function, int count, unsigned int input)
{
    AptActionPool *next = IncrementDequeLocation(mLast);
    if (next != mFirst) {
        mLast->mType = 2;
        mLast->mInput = input;
        mLast->mCall.mContext = context;
        mLast->mCall.mContext->AddRef(__PRETTY_FUNCTION__, APTANIMATION_CPP, 0x711);
        mLast->mCall.mFunction = function;
        mLast->mCall.mFunction->AddRef(__PRETTY_FUNCTION__, APTANIMATION_CPP, 0x713);
        mLast->mCall.mArgumentCount = count;
        mLast = next;
    }
}

void AptActionQueueC::AddFunctionFront(AptCIH *context, AptValue *function, int count, unsigned int input)
{
    AptActionPool *previous = DecrementDequeLocation(mFirst);
    if (previous != mLast) {
        mFirst = previous;
        mFirst->mType = 2;
        mFirst->mInput = input;
        mFirst->mCall.mContext = context;
        mFirst->mCall.mContext->AddRef(__PRETTY_FUNCTION__, APTANIMATION_CPP, 0x747);
        mFirst->mCall.mFunction = function;
        mFirst->mCall.mFunction->AddRef(__PRETTY_FUNCTION__, APTANIMATION_CPP, 0x749);
        mFirst->mCall.mArgumentCount = count;
    }
}

// Takes out the clip's next action, unless it is the one running, and closes the gap.
void AptActionQueueC::RemoveActionFor(AptCIH *cih)
{
    AptActionPool *item = GetFirstItem();
    while (!IsLastItem(item)) {
        if (item->mType == 1 && item->mAction.mCIH == cih) {
            if (item == GetCurItem()) {
                item = GetNextItem(item);
                continue;
            }
            if (item < mLast) {
                cih->Release(__PRETTY_FUNCTION__, APTANIMATION_CPP, 0x77d);
                memmove(item, item + 1, (mLast - item - 1) * sizeof(AptActionPool));
                mLast = DecrementDequeLocation(mLast);
                break;
            }
            if (item > mFirst) {
                cih->Release(__PRETTY_FUNCTION__, APTANIMATION_CPP, 0x784);
                memmove(mFirst + 1, mFirst, (item - mFirst) * sizeof(AptActionPool));
                mFirst = IncrementDequeLocation(mFirst);
                break;
            }
            if (item == mFirst) {
                mFirst = IncrementDequeLocation(mFirst);
                break;
            }
        }
        item = GetNextItem(item);
    }
}

int AptActionQueueC::GetDequeSize() const
{
    int count = mLast - mFirst;
    if (count >= 0)
        return count;
    return count + mSize;
}

AptActionQueueC::AptActionPool *AptActionQueueC::GetDequeLocation(int index) const
{
    int location = (mFirst - mPool + index) % mSize;
    if (location >= 0)
        return mPool + location;
    return mPool + (location + mSize);
}

void AptActionQueueC::RegisterReferences()
{
    int count = GetDequeSize();
    for (int i = 0; i < count; i++) {
        AptActionPool *item = GetDequeLocation(i);
        if (item->mType == 1) {
            AptValue::sReferenceRegistrationCb(0, item->mAction.mCIH, "AptAnimationPoolData::action.pCIH");
        } else if (item->mType == 2) {
            AptValue::sReferenceRegistrationCb(0, item->mCall.mContext, "AptAnimationPoolData::function.pContext");
            AptValue::sReferenceRegistrationCb(0, item->mCall.mFunction, "AptAnimationPoolData::function.pFuncDef");
        }
    }
}
