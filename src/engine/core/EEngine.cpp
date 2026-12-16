#include "engine/core/EEngine.h"
#include "base/core/EFileSystem.h"
#include "common/EVec3.h"
#include "engine/core/Background.h"
#include "engine/core/EAudio.h"
#include "engine/effects/EffectsManager.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/EScheduler.h"
#include "engine/manager/EAmbientScoreManager.h"
#include "engine/manager/EAnimManager.h"
#include "engine/manager/EBinaryManager.h"
#include "engine/manager/ECharacterManager.h"
#include "engine/manager/EControllerManager.h"
#include "engine/manager/EDatasetManager.h"
#include "engine/manager/EFlashManager.h"
#include "engine/manager/EFontManager.h"
#include "engine/manager/EModelManager.h"
#include "engine/manager/EShaderManager.h"
#include "engine/manager/ESocialAnimationSetManager.h"
#include "engine/manager/ESoundEventManager.h"
#include "engine/manager/ESoundTrackDataManager.h"
#include "engine/manager/ETextureManager.h"
#include "engine/manager/EffectsAttachmentManager.h"
#include "engine/manager/EffectsEmitterManager.h"
#include "engine/manager/EffectsSequencerManager.h"
#include "engine/resource/EResourceLoader.h"
#include "engine/resource/EResPrefetch.h"
#include "common/ERQuickdata.h"
#include "game/simulator/objectdata/EdithTreeSet.h"

#pragma implementation "engine/core/EEngine.h"

// Wii: _iVideoMode. 1 is PAL, at 50 frames a second.
extern const int _iVideoMode; // 0x500638
extern f32 _retracetime;      // 0x57B2D4  seconds in one video frame
extern int _d_retraces;       // 0x49FDC0  video frames the last update took
extern bool _enable_trace_log; // 0x5312A0
// The CPU's seconds in the last three updates.
extern f32 _cputime;    // 0x49FDD4
extern f32 _cputime_m1; // 0x49FDD8
extern f32 _cputime_m2; // 0x49FDDC

// What the constructor sets to identities. The names are ours: the Wii's are stripped.
struct EIdentityAxes {
    EVec3 mX;
    EVec3 mY;
    EVec3 mZ;
};
struct EIdentityQuat {
    f32 x, y, z, w;
};
extern EMat4 gIdentityMat4;        // 0x57B0D0
extern EIdentityQuat gIdentityQuat; // 0x57B110
extern EVec3 gZeroVec3;            // 0x57B120
extern EIdentityAxes gIdentityAxes; // 0x57B130

// Wii: the managers whose headers don't declare their one object. The last two classes' slots
// aren't checked, so they are declared only here.
extern EffectsAttachmentManager g_effectsAttachmentMan;       // 0x582080
extern EffectsEmitterManager g_effectsEmitterMan;             // 0x582DB8
extern EffectsSequencerManager g_effectsSequencerMan;         // 0x583AF0
extern EAmbientScoreManager g_ambientscoreman;                // 0x584828
extern EBinaryManager _binaryman;                             // 0x586FD0
extern EFontManager _fontman;                                 // 0x58B208
extern ESocialAnimationSetManager g_socialanimationsetman;    // 0x58F448
extern ESoundTrackDataManager g_soundtrackdataman;            // 0x590EB8

class EAudioStreamManager : public EResourceManager {
public:
    virtual ~EAudioStreamManager();
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};
class EMovieManager : public EResourceManager {
public:
    virtual ~EMovieManager();
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};
extern EAudioStreamManager _audiostreamman; // 0x586298
extern EMovieManager _movieman;             // 0x58CC78
extern EResourceManager *_pAudiosampleman;  // 0x596FF0
extern EResPrefetch _resPrefetch;           // 0x5A81F8

// Wii: ENgcFileSystem, what _eorFileSys really is; the PS2 class's name is not known.
class ENgcFileSystem : public EFileSystem {
public:
    virtual bool Init(EFile::DeviceType device); // 0x3E1B68
};

// Wii: _pMemoryCard, the memory card interface. Only the slot InitSubsystems calls.
class EMemoryCard {
public:
    virtual ~EMemoryCard();
    virtual int Init() = 0;
};
extern EMemoryCard *_pMemoryCard; // 0x4A3F20

EEngine::EEngine() : EGlobalManagerClient(5)
{
    mFrameReady.Create(2, 0);
    mInitialized = false;
    mVariableRate = false;
    field_0xc = true;
    _retracetime = _iVideoMode == 1 ? 0.02f : 1.0f / 60.0f;
    gIdentityMat4.Id();
    gIdentityQuat.x = gIdentityQuat.y = gIdentityQuat.z = 0.0f;
    gIdentityQuat.w = 1.0f;
    gZeroVec3.x = gZeroVec3.y = gZeroVec3.z = 0.0f;
    gIdentityAxes.mX.Set(1.0f, 0.0f, 0.0f);
    gIdentityAxes.mY.Set(0.0f, 1.0f, 0.0f);
    gIdentityAxes.mZ.Set(0.0f, 0.0f, 1.0f);
    mCurrentLevel = 0;
}

static inline void ReleaseIfBelowMax(ESemaphore &semaphore)
{
    if (semaphore.GetMaxCount() < semaphore.GetCount())
        semaphore.ESemaphore::Release();
}

// Wii: the frame semaphore is released twice there, without the test.
bool EEngine::Init()
{
    if (!InitSubsystems())
        return false;
    _pClockMan->Start(&_sysclock);
    _pClockMan->Start(&mFrameClock);
    ReleaseIfBelowMax(mFrameReady);
    ReleaseIfBelowMax(mFrameReady);
    Effects::SetSeed2(GetClockCycles());
    Effects::PreComputeRand32Table();
    PrintBanner();
    PrintConfiguration();
    EThread::PrintAllThreads();
    PrintHeapInfo();
    PrintPoolInfo();
    mInitialized = true;
    _enable_trace_log = true;
    return true;
}

bool EEngine::InitSubsystems()
{
    _pClockMan->Init();
    if (!InitFileSystem())
        return false;
    if (!_pGfx->Init())
        return false;
    _scratchBuffMan.Init();
    if (!InitResourceManagers())
        return false;
    Effects::InitializeEffectsSystem();
    if (!_pCtrlMan->Init())
        return false;
    if (_pMemoryCard->Init() != 1)
        return false;
    if (_pActualAudio)
        _pActualAudio->InitAudio();
    return true;
}

// The names pick each manager's pool sizes in EResourceManager::Init.
bool EEngine::InitResourceManagers()
{
    _pResLoader->Init();
    _pBackground->Init();
    _shaderman.Init("shaders");
    _textureman.Init("textures");
    _animman.Init("animations");
    _modelman.Init("models");
    if (_pAudiosampleman)
        _pAudiosampleman->Init("samples");
    _characterman.Init("characters");
    _datasetman.Init("datasets");
    ((EResourceManager &)_quickdataman).EResourceManager::Init("quickdatas");
    _flashman.Init("flashes");
    g_effectsAttachmentMan.Init("effectsAttachments");
    g_effectsEmitterMan.Init("effectsEmitters");
    g_effectsSequencerMan.Init("effectsSequencers");
    _fontman.Init("fonts");
    _edithtreesetman.Init("edithtreesets");
    _audiostreamman.Init("audiostreams");
    _movieman.Init("movies");
    _binaryman.Init("binaries");
    g_socialanimationsetman.Init("socialanimationsets");
    g_ambientscoreman.Init("ambientscores");
    g_soundtrackdataman.Init("soundtrackdatas");
    g_soundeventman.Init("soundevents");
    _resPrefetch.Init();
    return true;
}

// BUG: on both builds _edithtreesetman is started above but never shut down here.
void EEngine::ShutdownResourceManagers()
{
    _resPrefetch.Shutdown();
    _flashman.Shutdown();
    _datasetman.Shutdown();
    if (_pAudiosampleman)
        _pAudiosampleman->Shutdown();
    _audiostreamman.Shutdown();
    ((EResourceManager &)_quickdataman).EResourceManager::Shutdown();
    _binaryman.Shutdown();
    _movieman.Shutdown();
    _animman.Shutdown();
    _characterman.Shutdown();
    _modelman.Shutdown();
    _fontman.Shutdown();
    _shaderman.Shutdown();
    _textureman.Shutdown();
    g_ambientscoreman.Shutdown();
    g_socialanimationsetman.Shutdown();
    g_soundtrackdataman.Shutdown();
    g_soundeventman.Shutdown();
    g_effectsAttachmentMan.Shutdown();
    g_effectsEmitterMan.Shutdown();
    g_effectsSequencerMan.Shutdown();
    _pBackground->Shutdown();
    _pResLoader->Shutdown();
}

EEngine::~EEngine()
{
    if (!EGlobalManager::m_shutdownComplete)
        EGlobalManager::Shutdown();
    mFrameReady.Destroy();
}

bool EEngine::ManagedStartup()
{
    return true;
}

void EEngine::ManagedShutdown()
{
    _pEngine = 0;
}

void EEngine::ShutdownThreads(bool shutdownResources)
{
    if (_pCtrlMan)
        _pCtrlMan->Shutdown();
    if (_pActualAudio)
        _pActualAudio->Shutdown();
    Effects::ShutdownEffectsSystem();
    ShutdownResourceManagers();
    if (shutdownResources)
        SignalShutdown();
}

void EEngine::Reboot()
{
}

int EEngine::GetClockCycles()
{
    return 0;
}

void EEngine::ResetRingPeakUsage()
{
}

void EEngine::SignalShutdown()
{
}

int EEngine::GetMinRetraces()
{
    if (mVariableRate)
        return _d_retraces;
    return 1;
}

void EEngine::EnterMovieMode()
{
    _pResLoader->PauseLoads();
}

void EEngine::ExitMovieMode()
{
    _pResLoader->UnPauseLoads();
}

void EEngine::PostFrameUpdate()
{
    _pGfx->DrawTiming();
    _pGfx->EndFrame();
    _cputime_m2 = _cputime_m1;
    _cputime_m1 = _cputime;
    _cputime = _pClockMan->GetSec(&mCpuClock);
}

void EEngine::FrameComplete()
{
    _pSched->QueueCompletionEvent(mFrameReady);
}

void EEngine::PrintBanner()
{
}

void EEngine::PrintConfiguration()
{
}

void EEngine::PrintHeapInfo()
{
}

void EEngine::PrintPoolInfo()
{
}

bool EEngine::InitFileSystem()
{
    return ((ENgcFileSystem &)_eorFileSys).ENgcFileSystem::Init(EFile::DeviceType_Any);
}

#ifdef NON_MATCHING
// This matches, but can't be linked yet: the nops after it are the top of Idle's loop, and the
// rebuild drops the nops after a function it replaces. It can go in together with Idle.
void EEngine::ClearCurrentLevel(void *level)
{
    if (mCurrentLevel == level)
        mCurrentLevel = 0;
}
#endif

// Idle (0x3E4500), where main's thread ends at the lowest priority, is for (;;) {}. Not written
// here: the loop is a lone branch to itself, a shape tools/asm_filter.py refuses.

// The PS2 build reports no use for its two rings and the system heap: every count is 0.

void EEngine::GetDMARingMemoryUseInfo(HeapUseInfo *info)
{
    info->mName = "DMA Ring";
    info->mHeapId = 0x14;
    info->mUsed = 0;
    info->field_0x8 = 0;
    info->field_0xc = 0;
    info->field_0x10 = 0;
    info->field_0x14 = 0;
    info->field_0x18 = 0;
}

void EEngine::GetDMARingHeapInfo(HeapInfo *info)
{
    info->mName = "DMA Ring";
    info->field_0x24 = 0;
    info->mHeapId = 0x14;
}

void EEngine::GetTextureRingMemoryUseInfo(HeapUseInfo *info)
{
    info->mName = "Texture Ring";
    info->mHeapId = 0x15;
    info->mUsed = 0;
    info->field_0x8 = 0;
    info->field_0xc = 0;
    info->field_0x10 = 0;
    info->field_0x14 = 0;
    info->field_0x18 = 0;
}

void EEngine::GetTextureRingHeapInfo(HeapInfo *info)
{
    info->mName = "Texture Ring";
    info->field_0x24 = 0;
    info->mHeapId = 0x15;
}

void EEngine::GetMemoryUseSystemInfo(HeapUseInfo *info)
{
    info->mName = "System Heap";
    info->mHeapId = 0x17;
    info->mUsed = 1;
    info->field_0x8 = 0;
    info->field_0xc = 0;
    info->field_0x10 = 0;
    info->field_0x14 = 0;
    info->field_0x18 = 0;
}

void EEngine::GetSystemHeapInfo(HeapInfo *info)
{
    info->mName = "System Heap";
    info->field_0x24 = 0;
    info->mHeapId = 0x17;
}
