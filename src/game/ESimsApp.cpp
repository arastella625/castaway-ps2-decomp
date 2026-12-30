#include "game/ESimsApp.h"
#include "base/core/EFile.h"
#include "base/core/EFileSystem.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ERShader.h"
#include "engine/graphics/EWindow.h"
#include "engine/resource/ERTexture.h"
#include "game/CameraDirector.h"
#include "game/PlayerCheats.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/NghResFile.h"
#include "game/ui/targets/cas/CAFTarget.h"
#include "game/ui/targets/cas/CASTargetTSC6.h"
#include "weather/WeatherManager.h"
#include "engine/core/EEngine.h"
#include "engine/manager/EAnimManager.h"
#include "engine/manager/EAudioSampleManager.h"
#include "engine/manager/EBinaryManager.h"
#include "engine/manager/ECharacterManager.h"
#include "engine/manager/EDatasetManager.h"
#include "engine/manager/EFlashManager.h"
#include "engine/manager/EModelManager.h"
#include "engine/manager/EShaderManager.h"
#include "engine/manager/ETextureManager.h"
#include "common/ERQuickdata.h"
#include "engine/manager/ESocialAnimationSetManager.h"
#include "engine/manager/ESoundTrackDataManager.h"
#include "game/animation/AdultSimAnimator.h"
#include "game/animation/BoarAnimator.h"
#include "game/animation/ChimpAnimator.h"
#include "game/animation/EffectsAttachment.h"
#include "game/animation/QTimer.h"
#include "game/simulator/utility/BString2.h"
#include "game/statemachine/DummyMode.h"
#include "game/statemachine/ELiveMode.h"
#include "game/ui/targets/tsc5/SerializeUIGameData.h"
#include "game/level/ELevelManager.h"
#include "engine/manager/EAmbientScoreManager.h"
#include "engine/manager/EffectsEmitterManager.h"
#include "engine/manager/EffectsSequencerManager.h"
#include "game/simulator/objectdata/EdithTreeSet.h"
#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/statemachine/MUStateMachine.h"
#include "game/statemachine/TheSimsStateMachine.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "engine/core/EAudio.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/AptViewer.h"
#include "game/GameData.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/statemachine/StateMachine.h"
#include "game/ui/core/UIAMBIENT.h"
#include "game/ui/core/UIAUDIO.h"

// Wii: GetCurrentRenderer__Fv, the renderer, which draws the frame in one or more passes.
// Only the three slots UpdateDraw calls; names ours.
class RendererPasses {
public:
    u32 pad_0x0[8];

    virtual ~RendererPasses();
    virtual void Slot2();
    virtual void Slot3();
    virtual int GetPassCount();
    virtual void BeginPass(int pass);
    virtual void EndPass(int pass);
};

static inline RendererPasses *GetCurrentRenderer()
{
    return (RendererPasses *)_pRend;
}

// PS2 only: it writes a screenshot drawn in tiles to one TGA file, a row of tiles at a time.
// Names ours.
class ScreenshotWriter {
public:
    void Open(const char *name, int tilesX, int tilesY);                           // 0x41B378
    void GrabTile(int a, int tileX, int b, int tilesX, int c, int d);              // 0x41B530
    void WriteRow(int tilesX, int tilesY);                                         // 0x433FD0
    void Close();                                                                  // 0x434018
};
extern ScreenshotWriter gScreenshotWriter; // 0x594FD0

extern EAmbientScoreManager g_ambientscoreman;      // 0x584828
extern EffectsEmitterManager g_effectsEmitterMan;     // 0x582DB8
extern EffectsSequencerManager g_effectsSequencerMan; // 0x583AF0

extern ESocialAnimationSetManager g_socialanimationsetman; // 0x58F448
extern ESoundTrackDataManager g_soundtrackdataman;    // 0x590EB8

// Wii's names: the buttons of the game's commands.
extern EBtnToCmdAssoc g_simsCtrlCommands[]; // 0x49A7A8
extern int g_simsCtrlNumCommands;           // 0x49A9B8

// Has the console's power button set a flag (0x4A0720). Name ours.
void InstallPowerOffCallback(); // 0x433538
void InitPerformanceCounter(); // 0x19E228, Wii's name

extern char rebootName[]; // 0x525710, Wii's name

extern "C" int strnicmp(const char *a, const char *b, unsigned int count);

// Both volatile by Update, which keeps their accesses out of the branches' delay slots.
extern volatile int g_backgroundSaveInProgress; // 0x49FDF0, Wii's name; a byte there
extern volatile int gUpdateCount;               // 0x49A700, counts the calls of Update. Name ours.

// The game's sounds stop while a movie plays; the screens' don't.
void ESimsApp::UpdateAudio() const
{
    if (!mMoviePlaying && Globs::pSound)
        Globs::pSound->Update();
    UIAUDIO::Instance()->Update();
    UIAMBIENT::Instance()->Update();
    _pActualAudio->Update();
}

inline void ESimsApp::UpdateCheats() const
{
    if (_pCtrlMan) {
        EController *controller = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
        if (controller && controller->GetBtnPressedMask(0xFFFFFFFF))
            g_playerCheats.Capture(controller);
    }
}

inline void ESimsApp::UpdateApt() const
{
    if (gbUpdateUI) {
        _globals.mAptViewer->NewReadController(0, false, 0, true);
        _globals.mAptViewer->UpdateAll();
    }
}

inline void ESimsApp::UpdateGame() const
{
    if (!g_backgroundSaveInProgress)
        StateMachineManager::UpdateMachines(_dt);
    _gd.CopyrightUpdate(_dt);
}

void ESimsApp::Update()
{
    gUpdateCount++;
    UpdateCheats();
    UpdateApt();
    UpdateGame();
    UpdateAudio();
    UpdateShaders(0.0f);
    UpdateDraw();
}

// Wii: DrawGame__FP3ERC. The Flash screens are hidden while the camera is driven with its black
// bars up.
void DrawGame(ERC *rc)
{
    if (_pGfx->FrameBufferClearFlag())
        StateMachineManager::DrawMachines(rc);
    if (_gd.mDrawTopmost && _gd.mCAFTarget)
        _gd.mCAFTarget->Draw(rc);
    else if (_gd.mDrawTopmost && _gd.field_0x48)
        _gd.field_0x48->Draw(rc);
    if (_gd.mDrawTopmost && _globals.IsUIDrawEnabled()) {
        if (!_globals.mCameraDirector || !_globals.mCameraDirector->IsInControl() ||
            !_globals.mCameraDirector->GetLetterBox())
            _globals.mAptViewer->Draw(rc);
    }
}

void ESimsApp::UpdateShaders(f32 seconds) const
{
    f32 shaderTime = seconds != 0.0f ? seconds : _dt;
    f32 resourceTime = seconds != 0.0f ? seconds : _dt;
    int hour = 0;
    int minute = 0;
    int weather = 0;
    cSimulator *simulator = GetSimulator();
    if (simulator && simulator->GetMode() == 1) {
        if (!simulator->IsPausedAtAll() && !simulator->IsStopped())
            shaderTime *= simulator->GetSpeedMultiplier();
        else
            shaderTime = 0.0f;
        resourceTime = shaderTime;
    }
    WeatherManager *manager = GetWeatherManager();
    if (simulator && _globals.mHouse) {
        hour = simulator->GetGlobal(0);
        minute = simulator->GetGlobal(5);
        weather = manager->GetWeather();
    } else if (manager && !manager->IsSuspended() && manager->IsForceRain()) {
        hour = manager->mCurrentHour + GameTime::EpochHour;
        minute = manager->mCurrentMinute + GameTime::EpochMinute;
        weather = manager->GetWeather();
        shaderTime = manager->GetShaderDT();
        resourceTime = manager->GetShaderDT();
    }
    EShader::UpdateAll(shaderTime);
    ERShader::UpdateAll(resourceTime, hour, minute, weather);
}

// 9 of 244 words differ, all in the loop that looks for a free name: the addresses of `file` and
// _eorFileSys are in $s1 and $s0 (the game: $s0 and $s1), and the copy of `number` for Sprintf
// is one instruction later. Tried: do-while, for and while loops, `file` outside the loop, a
// reference or pointer to either (a reference to `file` turns the registers round but reads it
// through $s0), and Sprintf inside Create's arguments.
#ifdef NON_MATCHING
// The frame, then the screenshot if one was asked for: the whole frame again for each tile.
void ESimsApp::UpdateDraw()
{
    ERC *rc = _pGfx->Open((RCMode)0);
    mRC = rc;
    int passes = GetCurrentRenderer()->GetPassCount();
    for (int pass = 0; pass < passes; pass++) {
        GetCurrentRenderer()->BeginPass(pass);
        DrawGame(rc);
        StateMachineManager::DrawTopmostMachines(rc);
        _gd.CopyrightDraw(rc);
        GetCurrentRenderer()->EndPass(pass);
    }
    _pGfx->Close(rc);
    mRC = 0;
    if (mTakeScreenshot) {
        _pGfx->EndFrame();
        char name[0x100];
        int number = 0;
        EFile *file;
        for (;;) {
            number++;
            Sprintf(name, "screenshot%d.tga", number);
            _eorFileSys.Create(file, name, "r", EFile::DeviceType_Any, EFile::AccessMode_Any, 0);
            if (!file)
                break;
            _eorFileSys.Destroy(file);
        }
        gScreenshotWriter.Open(name, mScreenshotTilesX, mScreenshotTilesY);
        for (int y = mScreenshotTilesY - 1; y >= 0; y--) {
            for (int x = 0; x < mScreenshotTilesX; x++) {
                EWindow::ScaleForScreenshot(true, mScreenshotTilesX, mScreenshotTilesY, x, y);
                _pGfx->BeginFrame();
                ERC *tile = _pGfx->Open((RCMode)0);
                mRC = tile;
                EWindow window;
                window.Select(tile);
                DrawGame(tile);
                _pGfx->Close(tile);
                _pGfx->EndFrame();
                gScreenshotWriter.GrabTile(0, x, 0, mScreenshotTilesX, 1, 0);
            }
            gScreenshotWriter.WriteRow(mScreenshotTilesX, mScreenshotTilesY);
        }
        gScreenshotWriter.Close();
        EWindow::ScaleForScreenshot(true, 1, 1, 0, 0);
        _pGfx->BeginFrame();
        ERC *last = _pGfx->Open((RCMode)0);
        mRC = last;
        EWindow window;
        window.Select(last);
        StateMachineManager::DrawMachines(last);
        _pGfx->Close(last);
        EWindow::ScaleForScreenshot(false, 1, 1, 0, 0);
        mTakeScreenshot = 0;
    }
}
#endif

// SetNghName is inlined in parseCommandLine, though its own copy comes later in the game.
inline void ESimsApp::SetNghNameInline(const char *name) const
{
    if (strstr(name, ".ngh") || strstr(name, ".NGH")) {
        if (strlen(name) > 4) {
            strncpy(m_nameOfNgh, name, sizeof(m_nameOfNgh));
            m_nameOfNgh[0xf] = 0;
            _globals.field_0x164 = 0;
            if (stricmp("Island02.ngh", m_nameOfNgh) == 0)
                _globals.field_0x164 = 10;
            else if (stricmp("Island03.ngh", m_nameOfNgh) == 0)
                _globals.field_0x164 = 20;
        }
    }
}

// The options "-lot <number>" and "-ngh <file>". An argument can hold up to three words, and an
// option's value can be the rest of its own argument or the next one.
void ESimsApp::parseCommandLine()
{
    int count = mArgCount;
    char **args = (char **)mArgs;
    rebootName[0] = 0;
    for (int arg = 0; arg < count; arg++)
        ; // printed the arguments once, perhaps
    if (!args || count <= 0 || !args[0])
        return;
    strcpy(rebootName, args[0]);
    if (count < 2)
        return;
    int i = 0;
    while (i < count) {
        char *arg = args[0];
        i++;
        args++;
        char *space;
        int used;
    again:
        {
            char *space2 = 0;
            space = strchr(arg, ' ');
            if (space) {
                *space = 0;
                space2 = strchr(space + 1, ' ');
                if (space2)
                    *space2 = 0;
            }
            used = 0;
            if (arg[0] == '-') {
                char *option = arg + 1;
                char *value = i < count ? args[0] : 0;
                if (space)
                    value = space + 1;
                if (value && !*value)
                    value = 0;
                switch (*option) {
                case 'L':
                case 'l':
                    if (strnicmp(option, "lot", 3) == 0) {
                        int lot = AtoI(value);
                        if (lot > 0 && lot <= (int)NghResFile::GetNumHouses())
                            m_startLot = lot;
                        used = 1;
                    }
                    break;
                case 'N':
                case 'n':
                    if (strnicmp(option, "ngh", 3) == 0) {
                        used = 1;
                        SetNghNameInline(value);
                    }
                    break;
                // The game's jump table goes up to 't', which does nothing.
                case 'T':
                case 't':
                    break;
                }
            }
            if (used && space) {
                space = space2;
                used = 0;
            }
            if (space) {
                arg = space;
                goto again;
            }
        }
        if (used) {
            i += used;
            args += used;
        }
    }
}

const char *ESimsApp::GetAppName()
{
    return "The Sims Castaway";
}

const char *ESimsApp::GetBuildVersion()
{
    return "PS2 The Sims 2 Console Build B.08.09.0";
}

void ESimsApp::SetNghName(const char *name) const
{
    SetNghNameInline(name);
}
void ESimsApp::SetStartLot(int lot) const
{
    m_startLot = lot;
}

// Tells a resource manager where on the disc its archive starts.
static inline void SetDiscOffset(EResourceManager &manager)
{
    EFile *file = (EFile *)manager.EResourceManager::GetArchiveFile();
    if (file)
        manager.SetDiscOffset(file->GetLSN());
}

void ESimsApp::InitManagerArcOffsets2()
{
    SetDiscOffset(_levelman);
    SetDiscOffset(g_ambientscoreman);
    SetDiscOffset(_quickdataman);
    SetDiscOffset(_datasetman);
    SetDiscOffset(_animman);
    SetDiscOffset(g_soundeventman);
    EFile *file = (EFile *)_pAudiosampleman->GetArchiveFile();
    if (file)
        _pAudiosampleman->SetDiscOffset(file->GetLSN());
    SetDiscOffset(_characterman);
    SetDiscOffset(_binaryman);
    SetDiscOffset(_edithtreesetman);
    SetDiscOffset(g_effectsAttachmentMan);
    SetDiscOffset(g_effectsEmitterMan);
    SetDiscOffset(g_effectsSequencerMan);
    SetDiscOffset(_flashman);
}

void ESimsApp::InitManagerArcOffsets1()
{
    SetDiscOffset(_modelman);
    SetDiscOffset(_shaderman);
    SetDiscOffset(_textureman);
}

// The first picture, before anything else is loaded, and a logo that grows out of its middle: a
// frame at a time until it has its full size, then one more.
void ESimsApp::ShowInitialDisplay()
{
    ERShader *background = (ERShader *)_shaderman.AddRef(0x7F5ABC2D, 0, 0);
    ERShader *logo = (ERShader *)_shaderman.AddRef(0xA5C4DE6B, 0, 0);
    f32 scale = 0.1f;
    EWindow window;
    for (int frames = 1; frames >= 0;) {
        _pEngine->PreFrameUpdate();
        ERC *rc = _pGfx->Open((RCMode)0);
        window.Select(rc);
        if (background) {
            background->Select(rc, 0);
            rc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                     EVec4(1.0f, 1.0f, 1.0f, 1.0f), 0.0f);
        }
        if (logo) {
            logo->Select(rc, 0);
            f32 width = scale * 0.3f;
            f32 height = scale * 0.21428573f;
            rc->Rect(EVec2(0.5f - width, 0.5f - height), EVec2(0.5f + width, 0.5f + height),
                     EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), EVec4(1.0f, 1.0f, 1.0f, 1.0f), 0.0f);
        }
        _pGfx->Close(rc);
        if (scale < 0.99f) {
            scale += (1.0f - scale) * 0.3f;
        } else {
            frames--;
            scale = 1.0f;
        }
        _pEngine->PostFrameUpdate();
    }
    if (background)
        background->DelRef();
    if (logo)
        logo->DelRef();
}

void ESimsApp::LoadSimulatorGlobs()
{
    InitPerformanceCounter();
}

// The state machines that run the game: the flow of screens, the memory card and the loading
// screen. Their ids are the characters "SIMS", "MUST" and "LdSc".
void ESimsApp::initContinue()
{
    LoadSimulatorGlobs();
    StateMachineManager::Startup();
    StateMachineManager *manager = StateMachineManager::GetManager();
    StateMachine *machine = manager->AddMachine(new TheSimsStateMachine(0, 0x53494D53));
    machine->SetFlag(1); // Wii: EnableValidateHeapCheck
    machine->SetFlag(2); // Wii: EnableAutoTestLog
    manager->AddMachine(new MUStateMachine(0, 0x4D555354));
    manager->AddMachine(new LoadingScreenStateMachine(0, 0x4C645363));
}

// Wii's names; PS2 inlines them.
inline f32 QTimer::RealTime()
{
    return _pClockMan->GetSec(&_sysclock);
}

inline f32 QTimer::SetLastTime()
{
    mLast = RealTime();
    return GetLastTime();
}

inline f32 QTimer::LastTime()
{
    return RealTime() - mLast;
}

inline void *EWindow::operator new(unsigned int size)
{
    return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
}

void ESimsApp::Init()
{
    InitManagerArcOffsets1();
    _quickdataman.SetCurrentLanguage(0);
    ShowInitialDisplay();
    _shaderman.AddRef(0x7F5ABC2D, 0, 0);
    _levelman.Init("levels");
    InitManagerArcOffsets2();
    _datasetman.AddRef("introload", 0, 0);
    _modelman.AddRef(0x6D1F0956, 0, 0);
    _shaderman.AddRef(0x149B26BE, 0, 0);
    _shaderman.AddRef(0xE07ADEFC, 0, 0);

    // How long each manager took. Nothing reads the times.
    QTimer timer;
    f32 times[4];
    timer.SetLastTime();
    g_effectsAttachmentMan.AddRefAll();
    times[0] = timer.LastTime();
    timer.SetLastTime();
    g_socialanimationsetman.AddRefAll();
    times[1] = timer.LastTime();
    timer.SetLastTime();
    g_soundtrackdataman.AddRefAll();
    times[2] = timer.LastTime();
    timer.SetLastTime();
    g_soundeventman.AddRefAll();
    times[3] = timer.LastTime();
    timer.SetLastTime();

    SetNghNameInline("DEFAULT.NGH");
    g_playerCheats.StartClock();
    if (!_globals.mDefaultShader)
        _globals.mDefaultShader = (ERShader *)_shaderman.AddRef(0x1A18CA65, 0, 0);
    parseCommandLine();
    BString2::s_empty = (const u16 *)L"";
    u32 font = _globals.GetGameFontID();
    _datasetman.EResourceManager::AddRef(font, 0, 0);
    _globals.LoadIntroRequirements();
    _pCtrlMan->MapControllerCommands(g_simsCtrlCommands, g_simsCtrlNumCommands);

    if (!Globs::pNghResFile) {
        Globs::pNghResFile = new NghResFile;
        if (Globs::pNghResFile) {
            if (!SerializeUIGameData::m_bInitialized) {
                SerializeUIGameData::m_bInitialized = Globs::pNghResFile->RegisterSection(
                    (NghResFile::RegistryID)0x55697878, SerializeUIGameData::Save, SerializeUIGameData::Load,
                    SerializeUIGameData::SaveComplete);
            }
            SerializeUIGameData::AllocateLoadBuffers();
        }
    }

    mGameStateMan = new EGameStateMan;
    mGameStateMan->AddState(new DummyMode);
    mGameStateMan->AddState(new ELiveMode);
    _gd.SetBlackGraphicsBackgroundColor();
    mWindow = new EWindow;
    if (mWindow)
        mWindow->SetClip(TRect<f32>(0.0f, 0.0f, 1.0f, 1.0f));

    initContinue();
    InstallPowerOffCallback();
    _datasetman.EResourceManager::DelRef("introload", (EResourceManager::DelRefMode)1);
    AdultSimAnimator::InitStaticAnimationElements();
    ChimpAnimator::InitStaticAnimationElements();
    BoarAnimator::InitStaticAnimationElements();
}
