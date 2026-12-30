// AptCIH's inline constructor calls the out-of-line EAStringC(), as the game's does.
#define EASTRINGC_DEFER_INLINES
#include "Apt.h"
#include "AptArray.h"
#include "AptDate.h"
#include "AptMiscObjects.h"
#include "AptSound.h"
#include "AptNativeHash.h"
#include "_Apt.h"
#include "AptString.h"
#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"
#include "AptLoader.h"
#include "AptLinker.h"
#include "AptFile.h"
#include "AptGC.h"
#include "AptBoolean.h"
#include "AptFloat.h"
#include "AptInteger.h"
#include "AptActionInterpreter.h"
#include "AptScriptFunctionBase.h"
#include "common/StringFunctions.h"

// The game's free without the size, for a game that gives no mMemFreeSize.
void _passthruToMemFree(void *block, unsigned int size)
{
    gAptFuncs.mMemFree(block);
}

void _profileInit()
{
}

AptUserFunctions::AptUserFunctions()
    : mMemAlloc(0), mMemFree(0), mMemFreeSize(0), mAssert(0), mSetBackgroundColour(0), mTrace(0),
      mSaveInput(0), mScreenGrab(0), mLoadAnimation(0), mUnloadAnimation(0), mLoaded(0), mMovieAttached(0),
      mFSCommand(0), mLoadVariables(0), mLoadVariablesNULL(0), mSetExternMember(0), mGetExternMember(0),
      mSendVariables(0), mLoadString(0), mUnloadString(0), mDrawString(0), mLoadSound(0), mUnloadSound(0),
      mStartSound(0), mStartSoundStream(0), mLoadBitmap(0), mUnloadBitmap(0), mLinkBitmap(0), mLoadShape(0),
      mUnloadShape(0), mSetVertexMatrix(0), mSetColourTransform(0), mDrawShape(0), mCustomRender(0),
      mHitTestShape(0), mGetRealTimeClock(0), mGetBytesTotal(0), mGetBytesLoaded(0), mVariableNotFound(0),
      mGetStageHeight(0), mGetStageWidth(0)
{
    mCustomRenderWantsSettings = 0;
}

void AptInitialize(const AptInitParmsT *parms, bool debugger)
{
    AptInitParmsT defaults;
    const AptInitParmsT *used = parms ? parms : &defaults;
    gAptInitParms = *used;
    if (!gstrTempString.IsValid())
        gstrTempString.Validate();
    bDefaultMouseWheel = false;
    bPrintZombieReferences = used->mPrintZombieReferences;
    if (!gAptFuncs.mMemFreeSize)
        gAptFuncs.mMemFreeSize = _passthruToMemFree;
    AptInitializeGC();
    EAStringC::MemInitialize(&gAptFuncs);
    StringPool::Initialize(used->mStringPoolSize);
    gpValuesToRelease = new AptValueVector(used->mValuesToRelease);
    if (used->mMaxZombies == 0)
        gpZombieVector = 0;
    else
        gpZombieVector = new AptValueVector(used->mMaxZombies);
    AptValueInitialize();
    gAptActionInterpreter.initialize(*used);
    gpLoader = new AptLoader;
    gpLinker = new AptLinker;
    gpSavedInputCheckpoints = new AptSavedInputCheckpoints;
    gpPool = new AptAnimationPoolData(*used);
    _profileInit();
    AptMath::ClipStackInit(0x80);
    bInitialized = 1;
}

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

// The walk over the values still allocated does nothing in the release build.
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


// Plays back one tick of the saved inputs, unless they wait for a file. The low two bits of a
// record's first byte after the tick say what it is: 0 and 1 are input, 2 is the name of a file
// that has to be loaded here and 3 is a screen grab.
//
// NON_MATCHING: 42 of 1029 words differ (aligned; 164 as they lie). For the screen grab the game
// reads mIndex again where we still have it in a register from the loop's test, and the
// registers of the addresses after that differ. Tried: the test turned round, with a local and
// as a for with a break; the word read by an inline function, a macro and a packed struct; the
// pointer moved by a method; the Wii's fourth case, 7, which can't be reached.
#ifdef NON_MATCHING
void _playbackSavedInputs(unsigned int milliseconds)
{
    int end = gSIPlayback.mIndex + 1;
    while (gSIPlayback.mRecords && gSIPlayback.mIndex != end) {
        if (gpSavedInputCheckpoints->CanContinueSavedInputs()) {
            while (gSIPlayback.ReadWord() <= gSIPlayback.mIndex) {
                gSIPlayback.mNext += 4;
                switch (*gSIPlayback.mNext & 3) {
                case 0:
                case 1: {
                    unsigned int input = gSIPlayback.ReadWord();
                    gSIPlayback.mNext += 4;
                    gpPool->addInput(input);
                    break;
                }
                case 2: {
                    const char *name = (const char *)++gSIPlayback.mNext;
                    gSIPlayback.mNext += strlen(name) + 1;
                    gpSavedInputCheckpoints->Checkpoint(EAStringC(name));
                    break;
                }
                case 3:
                    gSIPlayback.mNext++;
                    if (!gbSavedInputsEnabled) {
                        char name[16];
                        sprintf(name, "%06d", gSIPlayback.mIndex);
                        gAptFuncs.mScreenGrab(name);
                    }
                    break;
                }
            }
        }
        if (gSIPlayback.mNext - gSIPlayback.mRecords >= gSIPlayback.mCount) {
            gSIPlayback.mRecords = 0;
            gSIPlayback.mNext = 0;
            if (gbSavedInputsEnabled)
                gbSavedInputsEnabled = 0;
            break;
        }
        AptCIH *clip;
        if (gpSavedInputCheckpoints->CanContinueSavedInputs() &&
            (clip = gpPool->mDisplayList.mState->mHead->mNext) != 0 && clip->isAnimationInst(false)) {
            if (_tick(1))
                _addScreenGrabToSavedInputs();
            gSIPlayback.mIndex++;
        } else {
            gpLinker->Update();
            break;
        }
    }
}
#endif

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

// Calls a function of the movie with count strings, target being the variable that holds its
// object (0: the main movie), and puts the text it returns in result.
void AptCallFunction(const char *name, char *result, const char *target, int count, ...)
{
    AptString *arguments[32];
    AptValue *object;
    if (target) {
        EAStringC path(target);
        object = gAptActionInterpreter.getVariable(_AptGetAnimationAtLevel(0), 0, &path, 1, 1, 0);
    } else {
        object = _AptGetAnimationAtLevel(0);
    }
    char *next = (char *)__builtin_next_arg(count) - (8 - 4) * 8; // 4 registers used by named arguments
    int i;
    for (i = 0; i < count; i++) {
        arguments[i] = AptString::Create();
        arguments[i]->cpy(*(const char **)((next += 8) - 8));
    }
    for (i = count - 1; i >= 0; i--)
        gAptActionInterpreter.stackPush(arguments[i]);
    EAStringC function(name);
    AptValue *value = gAptActionInterpreter.getVariable(object, 0, &function, 1, 1, 0);
    void *data = AptScriptFunctionBase::PushStaticData();
    gAptActionInterpreter.callFunction(object, value, count);
    AptScriptFunctionBase::PopStaticData(data);
    if (result)
        gAptActionInterpreter.stackAt(0)->toString(result);
    gAptActionInterpreter.stackPop();
}

void AptDebugPlaySavedInputs(AptSavedInputRecord *records, int count)
{
    gSIPlayback.mRecords = (const unsigned char *)records;
    gSIPlayback.mNext = (const unsigned char *)records;
    gSIPlayback.mCount = count;
    gSIPlayback.mIndex = 0;
}

extern "C" const char _ctype_[];
#define isspace(c) ((_ctype_ + 1)[(int)(c)] & 8)
#define isdigit(c) ((_ctype_ + 1)[(int)(c)] & 4)
#define isupper(c) ((_ctype_ + 1)[(int)(c)] & 1)
#define tolower(c) ({ int x = (c); isupper(x) ? (x - 'A' + 'a') : x; })

// 0.1, 0.01 and so on.
extern "C" const float sTenths[17]; // 0x4DDDE0, name ours

// NON_MATCHING: 3 of 174 words differ: the game negates the exponent behind a branch-likely
// (beql, negu) and we get a conditional move (movz). Tried: *= -1, *= sign, a switch on sign, an
// else branch, if (sign != -1) with an empty body, a goto.
#ifdef NON_MATCHING
float Apt_atoff(const char *text)
{
    int c;
    while (isspace(*text))
        text++;
    bool positive = true;
    c = *text;
    if (c == '+') {
        text++;
    } else if (c == '-') {
        text++;
        positive = false;
    }
    float value = 0.0f;
        while (isdigit(c = *text))
        value = value * 10.0f + (c - '0'), text++;
    if (*text == '.') {
        text++;
        const float *next = sTenths;
        float scale = *next;
        while (isdigit(c = *text) && next < sTenths + 17)
            value += scale * (c - '0'), text++, scale = *++next;
    }
    while (isdigit(*text))
        text++;
    if (tolower(*text) == 'e') {
        text++;
        int sign = 1;
        if (!isdigit(c = *text)) {
            if (c == '-')
                sign = -1;
            text++;
        }
        int exponent = 0;
        while (isdigit(c = *text))
            exponent = exponent * 10 + (c - '0'), text++;
        if (sign == -1)
            exponent *= -1;
        while (exponent < 0) {
            value *= 0.1f;
            exponent++;
        }
        while (exponent > 0) {
            value *= 10.0f;
            exponent--;
        }
    }
    return positive ? value : -value;
}
#endif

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
