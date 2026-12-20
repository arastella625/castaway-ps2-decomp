#include "Apt.h"
#include "AptArray.h"
#include "AptString.h"
#include "AptNativeHash.h"
#include "_Apt.h"
#include "AptLoader.h"
#include "common/StringFunctions.h"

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
