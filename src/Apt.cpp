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
#include "common/StringFunctions.h"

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

void _AptInternalRender()
{
    if (gpPool) {
        gpPool->clearBIL();
        AptMath::ClipStackPushUnit();
        gpPool->mDisplayList.render(gpRenderingContext, (AptMaskRenderOperation)0);
        AptMath::ClipStackPop();
    }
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

int AptGetSwfVersion()
{
    return nSwfVersion;
}

// Wii: finishes loading a movie read asynchronously.
void AptCompleteAnimationAsyncLoad(AptSharedPtr<AptFile> file, void *a, void *b, void *c)
{
    gpLoader->CompleteLoad(file, a, b, c);
}
