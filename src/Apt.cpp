// AptCIH's inline constructor calls the out-of-line EAStringC(), as the game's does.
#define EASTRINGC_DEFER_INLINES
#include "Apt.h"
#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"
#include "AptArray.h"
#include "AptDate.h"
#include "AptMiscObjects.h"
#include "AptSound.h"
#include "AptString.h"
#include "AptNativeHash.h"
#include "_Apt.h"
#include "AptLoader.h"
#include "AptLinker.h"
#include "AptFile.h"
#include "AptGC.h"
#include "AptBoolean.h"
#include "AptFloat.h"
#include "AptInteger.h"
#include "AptActionInterpreter.h"
#include "common/StringFunctions.h"

void AptShutdown(int force)
{
    gAptActionInterpreter.mShuttingDown = 1;
    AptMath::ClipStackShutdown();
    gpPool->PreDestroy();
    AptUpdateZombieVector(true);
    delete gpLoader;
    delete gpLinker;
    delete gpSavedInputCheckpoints;
    AptValueShutdown(force);
    CleanAllNativeFunctions();
    AptGC::CleanAll();
    AptValueShutdownRemaining();
    gpValuesToRelease->ReleaseValues();
    delete gpPool;
    gpPool = 0;
    delete gpZombieVector;
    gpZombieVector = 0;
    gstrTempString.Clear();
    StringPool::Teardown();
    gpValuesToRelease->ReleaseValues();
    delete gpValuesToRelease;
    gpValuesToRelease = 0;
    EAStringC::MemUninitialize();
    gAptActionInterpreter.shutdown();
    AptBoolean::ClearPool();
    AptInteger::ClearPool();
    AptFloat::ClearPool();
    StringPool::ClearTemporaryPool();
    bInitialized = 0;
}

// The four sizes the caller passes are ignored in both builds.
void AptAllocatorInitialize(unsigned int a, unsigned int b, unsigned int c, unsigned int d)
{
    AptValueGC_PoolManager::StaticInitialize();
    gpNonGCPoolManager = new DOGMA_PoolManager(0, 0, 0, 0, 0, false, 0, false, 0, true);
    gpGCPoolManager = new AptValueGC_PoolManager(0, 0);
}

#ifdef NON_MATCHING
// The walk over the values still allocated does nothing in the release build.
// All 44 instructions match but for two nops: the walk is a loop of four instructions around a
// call, which the game's assembler left alone and tools/asm_filter.py pads to six.
void AptAllocatorShutdown()
{
    if (gpGCPoolManager->mAllocations || gpGCPoolManager->GetFirstOutsideAllocation()) {
        AptValue *value = gpGCPoolManager->GetFirstAptValue();
        while (value)
            value = gpGCPoolManager->GetNextAptValue(value);
    }
    delete gpNonGCPoolManager;
    delete gpGCPoolManager;
}
#endif

void AptInitializeGC()
{
    AptGC::Initialize();
}

void CleanAllNativeFunctions()
{
    AptArray::CleanNativeFunctions();
    AptDate::CleanNativeFunctions();
    AptMathObj::CleanNativeFunctions();
    AptKey::CleanNativeFunctions();
    AptLoadVars::CleanNativeFunctions();
    AptSound::CleanNativeFunctions();
    AptScriptColour::CleanNativeFunctions();
    AptXml::CleanNativeFunctions();
    AptXmlNode::CleanNativeFunctions();
    AptCharacterInst::CleanNativeFunctions();
    AptString::CleanNativeFunctions();
    AptError::CleanNativeFunctions();
}

// Wii: the movie loaded at a level: the root display list's child at that depth. A missing one
// is made, an empty level instance (type 0x13).
AptCIH *_AptGetAnimationAtLevel(int level)
{
    if (!gpPool || !gpPool->mDisplayList.mState)
        return 0;
    for (AptCIH *cih = gpPool->mDisplayList.mState->mHead; cih; cih = cih->mNext) {
        if (cih->mDepth == level)
            return cih;
    }
    AptCIH *cih = new AptCIH((AptVirtualFunctionTable_Indices)0x13, 0, 0);
    cih->setGCRoot(1);
    gpPool->mDisplayList.mState->insert(level, cih);
    return cih;
}

// Wii: the size of the movie at the bottom of the root display list.
void AptGetAnimationSize(int *width, int *height)
{
    if (gpPool && gpPool->mDisplayList.mState) {
        AptCIH *cih = gpPool->mDisplayList.mState->mHead->mNext;
        if (cih && cih->isAnimationInst(false)) {
            AptCharacterSpriteInstBase *animation = gpPool->mDisplayList.mState->mHead->mNext->getAnimationInst();
            if (width)
                *width = animation->mCharacter->mAnimation.mWidth;
            if (height)
                *height = animation->mCharacter->mAnimation.mHeight;
        } else {
            if (width)
                *width = 0;
            if (height)
                *height = 0;
        }
    }
}

void AptSetValidFocusButton()
{
    gpPool->setValidFocusButton();
}

void AptLoadAnimation(const char *movie, const char *target)
{
    EAStringC targetName(target);
    gbBackgroundColorSet = 0;
    gpLinker->Load(EAStringC(movie), targetName);
}

// Wii: names the grab after the tick, asks the game for it, then records it as input type 3.
void _addScreenGrabToSavedInputs()
{
    if (gbSavedInputsEnabled) {
        char name[16];
        sprintf(name, "%06d", gnCurTick);
        gAptFuncs.mScreenGrab(name);
        AptSavedInputRecord record;
        record.mTick = gnCurTick;
        record.mType = 3;
        gAptFuncs.mSaveInput(&record, 5);
    }
}

// Runs the movie for the milliseconds given and those the last call left over, a frame at a
// time; returns whether any frame ran. While inputs are being saved, one frame a call.
int _tick(unsigned int milliseconds)
{
    int ticked = 0;
    if (!gpPool->mDisplayList.mState->mHead->mNext->isAnimationInst(false))
        return 0;
    AptCharacterAnimationInst *animation = gpPool->mDisplayList.mState->mHead->mNext->getAnimationInst();
    unsigned int frameTime = animation->mCharacter->mAnimation.mFrameTime;
    milliseconds += animation->mLeftoverTime;
    while (milliseconds >= frameTime) {
        gpPool->tickIntervalTimers(frameTime);
        gpPool->mDisplayList.tick();
        gpPool->runActions();
        gpPool->ProcessInputs();
        gpLinker->Update();
        gnCurTick += frameTime;
        milliseconds -= frameTime;
        ticked = 1;
        if (!gpPool->mDisplayList.mState->mHead->mNext->isAnimationInst(false))
            return 1;
        if (gbSavedInputsEnabled)
            break;
    }
    if (gpPool->mDisplayList.mState->mHead->mNext->isAnimationInst(false))
        gpPool->mDisplayList.mState->mHead->mNext->getAnimationInst()->mLeftoverTime = milliseconds;
    return ticked;
}

#ifdef NON_MATCHING
// 142 of 143 words aligned: the loop that clears files is six instructions and its delay slot in
// the game, and tools/asm_filter.py pads such a loop to six in all. The game's assembler may have
// counted from a label inside the loop.
void _AptInternalUpdate(unsigned int milliseconds)
{
    // Holds every file, so none is deleted while the frame runs.
    AptSharedPtr<AptFile> files[96];
    gpLoader->GetFileVector(files, 96);
    if (gSIPlayback.mRecords) {
        _playbackSavedInputs(milliseconds);
    } else {
        AptCIH *root = gpPool->mDisplayList.mState->mHead->mNext;
        if (root && root->isAnimationInst(false)) {
            if (_tick(milliseconds))
                _addScreenGrabToSavedInputs();
        } else {
            gpLinker->Update();
            gpPool->mInputCount = 0;
        }
    }
    gpValuesToRelease->ReleaseValues();
    if (gbGarbageCollectThisFrame) {
        AptGC::CleanUnreachable();
        gbGarbageCollectThisFrame = false;
    }
}
#endif

void _AptInternalRender()
{
    if (gpPool) {
        gpPool->clearBIL();
        AptMath::ClipStackPushUnit();
        gpPool->mDisplayList.render(gpRenderingContext, (AptMaskRenderOperation)0);
        AptMath::ClipStackPop();
    }
}

void AptUpdate(unsigned int milliseconds)
{
    if ((int)(gAptOptFlags & 1))
        AptFastStack::Begin(2, 0x4000);
    _AptInternalUpdate(milliseconds);
    if (AptFastStack::IsActive())
        AptFastStack::End();
}

void AptRender()
{
    _AptInternalRender();
}

// Live input is dropped while saved inputs play back.
void AptAddToInputQueue(AptInputType type, AptInputState state, AptInputController controller)
{
    if (!bInitialized)
        return;
    if (gSIPlayback.mRecords)
        return;
    if (!gpPool)
        return;
    gpPool->addInput(type, state, controller);
}

void AptDebugPlaySavedInputs(AptSavedInputRecord *records, int count)
{
    gSIPlayback.mRecords = records;
    gSIPlayback.mNext = records;
    gSIPlayback.mCount = count;
    gSIPlayback.mIndex = 0;
}

void AptSetXMLImplementor(IAptXmlImpl *impl)
{
    if (impl)
        gpAptXmlImpl = impl;
}

void AptFlushInputQueue()
{
    if (gSIPlayback.mRecords)
        return;
    if (!gpPool)
        return;
    gpPool->mInputCount = 0;
}

void AptRegisterGlobalReferences()
{
    gpPool->RegisterReferences();
    if (gpObjRegistrationHash)
        gpObjRegistrationHash->RegisterReferences(0);
}

int AptGetSizeOfAptValue(const AptValue *value)
{
    if (value->getVtblIndex() == 0x25)
        return ((const AptExtObject *)value)->GetSize();
    return AptValueSizesByVType[value->getVtblIndex()];
}

void *AptNonGCAllocSaveSize(unsigned int size)
{
    unsigned int *block = (unsigned int *)gpNonGCPoolManager->Allocate(size + 4);
    *block = size;
    return block + 1;
}

void AptNonGCFreeSavedSize(void *block)
{
    unsigned int *start = (unsigned int *)block - 1;
    gpNonGCPoolManager->Deallocate(start, *start + 4);
}

void AptPartialGarbageCollection()
{
    gbGarbageCollectThisFrame = true;
}

void AptSetSwfVersion(int version)
{
    nSwfVersion = version;
}

int AptGetSwfVersion()
{
    return nSwfVersion;
}

void AptUpdateZombieVector(bool force)
{
    if (!gpZombieVector)
        return;
    int i = gpZombieVector->GetNumValues() - 1;
    while (i >= 0) {
        if (i >= gpZombieVector->GetNumValues())
            break;
        AptCIH *cih = gpZombieVector->GetAt(i)->c_cih(true);
        if (cih->getZombieState() == 1 && (force || cih->getZombieCount() == 0)) {
            AptCharacterAnimationInst *animation = cih->getAnimationInst();
            gpZombieVector->RemoveAt(i);
            cih->setZombieState(0);
            animation->mFile->setState(AptFile::State_4);
            animation->mFile = AptSharedPtr<AptFile>(0);
            cih->setGCRoot(0);
            cih->mCharacterInst->PreDestroy();
            cih->mCharacterInst->DestroyGCPointers();
            delete cih->mCharacterInst;
            cih->mCharacterInst = 0;
            AptPartialGarbageCollection();
        }
        i--;
    }
}

// Wii: finishes loading a movie read asynchronously.
void AptCompleteAnimationAsyncLoad(AptSharedPtr<AptFile> file, void *a, void *b, void *c)
{
    gpLoader->CompleteLoad(file, a, b, c);
}
