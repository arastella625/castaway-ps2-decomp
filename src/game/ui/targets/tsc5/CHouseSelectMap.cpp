#include "game/ui/targets/tsc5/CHouseSelectMap.h"
#include "weather/WeatherManager.h"
#include "common/EGlobal.h"
#include "engine/core/EEngine.h"
#include "engine/effects/EffectsManager.h"
#include "engine/effects/FrameEffectsManager.h"
#include "engine/manager/EAnimManager.h"
#include "engine/manager/ECharacterManager.h"
#include "engine/manager/EDatasetManager.h"
#include "engine/manager/EModelManager.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"
#include "engine/resource/ERModel.h"
#include "common/EString.h"
#include "game/EHouse.h"
#include "game/ISimsObjectModel.h"
#include "game/CameraDirector.h"
#include "game/interactor/CameraManager.h"
#include "game/level/EIDirLight.h"
#include "game/level/ERLevel.h"
#include "game/level/EResourceManager.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/statemachine/LoadingScreenStateMachine.h"

// Wii's name: the level manager, whose resources are the lots' levels. A stand-in for its class:
// only EResourceManager's functions are called.
class ELevelManager : public EResourceManager {
public:
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 a, u32 b);
};
extern ELevelManager _levelman; // 0x50ACA0

// The camera director at _globals +0x190, on Wii as well; GetCameraDirector's is at +0x1d0.
static inline CameraDirector *GetMapCameraDirector(EGlobal &globals)
{
    return globals.field_0x190;
}

static inline bool IsNewMainMenuEnabled(const EGlobal &globals)
{
    return globals.mEnableNewMainMenu;
}

// Wii's names. WeatherManager.h has no fields there yet.
static inline void SetLightningSpeedMultiplier(WeatherManager *weather, f32 speed)
{
    *(f32 *)((u8 *)weather + 0xb8) = speed;
}

static inline void SetLightningRateMultiplier(WeatherManager *weather, f32 rate)
{
    *(f32 *)((u8 *)weather + 0xbc) = rate;
}

// Wii's, both.
static inline void SetGlobalSpeed(EAnimController *controller, f32 speed)
{
    *(f32 *)((u8 *)controller + 0x5c) = speed;
}

typedef void (*PostComputeFunc)(u32, const EMat4 &, ERCharacter *, EMat4 *);
static inline void SetPostComputeCallback(EAnimController *controller, PostComputeFunc func, u32 user)
{
    *(PostComputeFunc *)((u8 *)controller + 0x6c) = func;
    *(u32 *)((u8 *)controller + 0x70) = user;
}

// Wii: Level::LightingEntry, one row of a lighting sequence. Only its colours.
struct Level::LightingEntry {
    u32 pad_0x0;
    EVec3 *mColor0; // 0x04  names ours
    u32 pad_0x8[2];
    EVec3 *mAmbientColor; // 0x10
    u32 pad_0x14[4];
    EVec3 *mColor1; // 0x24
    u32 pad_0x28[3];
    EVec3 *mColor5; // 0x34
    u32 pad_0x38;
    EVec3 *mColor3; // 0x3c
    u32 pad_0x40;
    EVec3 *mColor4; // 0x44
    u32 pad_0x48;
    u32 field_0x4c; // 0x4c

    LightingEntry() { field_0x4c = 0; }
};

// Wii's: an entry with room for the colours it points at, for a time between two rows.
struct CreatedLightingEntry : public Level::LightingEntry {
    EVec3 mColorValue0; // 0x50
    EVec3 mColorValue1; // 0x5c
    EVec3 mColorValue2; // 0x68
    EVec3 mColorValue3; // 0x74
    EVec3 mColorValue4; // 0x80
    EVec3 mColorValue5; // 0x8c

    CreatedLightingEntry()
    {
        mColor0 = &mColorValue0;
        mColor1 = &mColorValue1;
        mColor5 = &mColorValue5;
        mAmbientColor = &mColorValue2;
        mColor3 = &mColorValue3;
        mColor4 = &mColorValue4;
    }
};

extern f32 _gamedt; // 0x49FDC8, Wii's name
extern "C" void srand(unsigned int seed);
extern "C" int rand();
u32 GetClockCycleCount(); // 0x34B478, Wii's name

inline void CHouseSelectMap::operator delete(void *block)
{
    MainHeap()->Free(block);
}

CHouseSelectMap::CHouseSelectMap()
    : mCamera(0), mNumLots(0), mLot(0), mLevel(0), mLevelID(0), mModel(0), mAnim(0), mCharacter(0),
      mInstance(0), mObjectModel(0), mAnimController(0), mHour(6.0f), mTimeSpeed(1800.0f),
      mTimeStep(0.0f), mDatasetID(0), mPlaying(true), mLevelPending(0), mDatasetPending(0),
      mSlideshowState(0), mShowTime(15.0f), mNextLot(0), mNextLevel(0), mNextLevelID(0),
      mNextDatasetID(0), mNextLevelPending(0), mNextDatasetPending(0), mSlideshowPaused(0)
{
    WeatherManager *weather = GetWeatherManager();
    if (weather)
        weather->Reset();
    if (_globals.mEnableNewMainMenu) {
        srand(GetClockCycleCount());
        mNumLots = 26;
        mLot = rand() % mNumLots;
        mLevelID = _globals.GetHouseLevelId(GetHouseNameText(s_lots[mLot].mLot));
        mTimeSpeed = 600.0f;
        mTime.SetTime(GameTime::GameStartYear, GameTime::GameStartMonth, GameTime::GameStartDay,
                      GameTime::GameStartHour, GameTime::GameStartMinute, GameTime::GameStartSecond);
        mDatasetPending = 1;
        mDatasetID = LoadHousePreloadDataset(s_lots[mLot].mLot, "");
        mLevel = 0;
        LoadingScreenStateMachine::StartingLoad((CLoadingScreen::eLoadingScreenMode)0);
        mLevelPending = 1;
    } else {
        mLevelID = 0xBAFAC2DB;
        EString name;
        name.Format("worldmap");
        mDatasetID = EResourceManager::CalcId(name.data, true);
        if (_datasetman.IsValid(mDatasetID)) {
            LoadingScreenStateMachine::StartingLoad((CLoadingScreen::eLoadingScreenMode)0);
            mDatasetPending = 1;
            mLevelPending = 1;
            _datasetman.AddRefAsync(name.data);
        } else {
            mDatasetPending = 0;
            mDatasetID = 0;
            mLevelPending = 1;
            mLevel = (ERLevel *)_levelman.EResourceManager::AddRefAsync(mLevelID);
            if (mLevel) {
                LoadingScreenStateMachine::LoadFinishing();
                Reset();
            } else {
                LoadingScreenStateMachine::StartingLoad((CLoadingScreen::eLoadingScreenMode)0);
            }
        }
    }
    if (!_globals.mEnableNewMainMenu) {
        mModel = (ERModel *)_modelman.AddRefAsync(0x163A9963);
        mAnim = (ERAnim *)_animman.AddRefAsync(0xD5719246);
        mCharacter = (ERCharacter *)_characterman.AddRefAsync(0x163A9963);
        mAnimDef.SetModelID(0x163A9963);
        mAnimDef.SetAnimationID(0xD5719246);
    }
    mCamera = new ESimsCam;
    if (mCamera) {
        mCamera->ForceFullScreenViewport();
        mCamera->GetWin()->SetFrustumType(1);
        mCamera->SetFov(45.0f);
        mCamera->SetZoom(mCamera->mParams->mMaxZoom);
        mCamera->UpdateWin();
    }
    if (mLevel)
        Reset();
}

CHouseSelectMap::~CHouseSelectMap()
{
    DeallocateNextLot();
    DeallocateCurrentLot();
    if (_globals.mCameraDirector)
        _globals.mCameraDirector->Disable();
    delete mCamera;
    mCamera = 0;
    if (_globals.mEnableNewMainMenu) {
        WeatherManager *weather = GetWeatherManager();
        weather->SetForceRain(false);
        SetLightningSpeedMultiplier(weather, 1.0f);
        SetLightningRateMultiplier(weather, 1.0f);
    }
}

// Drops the shown lot: its dataset, the effects, the engine's current level, the camera's depth
// of field, and with the old main menu a model, an animation and a character it had loaded.
void CHouseSelectMap::DeallocateCurrentLot()
{
    if (mDatasetID) {
        _datasetman.DelRefAsync(mDatasetID, (EResourceManager::DelRefMode)0);
        mDatasetID = 0;
        mDatasetPending = 0;
    }
    if (mLevel) {
        Effects::EffectsManager::GetSingleton()->DeleteAll();
        if (_globals.mEnableNewMainMenu == false) {
            delete mInstance;
            mInstance = 0;
            mObjectModel = 0;
        }
        // Wii: EEngine::SetCurrentLevel(0), inlined on PS2.
        ((int *)_pEngine)[8] = 0;
        mLevel = 0;
        mLevelPending = 0;
        FrameEffectsManager *effects =
            GetMapCameraDirector(_globals)->GetFrameEffectsManager();
        if (effects) {
            FrameEffect *depthOfField = effects->DepthOfFieldObject();
            if (depthOfField && depthOfField->GetEffectState() != 1)
                depthOfField->Enable(false);
        }
    }
    if (!_globals.mEnableNewMainMenu) {
        _modelman.DelRefAsync(0x163A9963, (EResourceManager::DelRefMode)1);
        _animman.DelRefAsync(0xD5719246, (EResourceManager::DelRefMode)1);
        _characterman.DelRefAsync(0x163A9963, (EResourceManager::DelRefMode)1);
    }
    if (mLevelID)
        _levelman.DelRefAsync(mLevelID, (EResourceManager::DelRefMode)1);
}

// Shows mLevel: the weather and the light for its lot (one fixed light with the old main menu),
// the camera, and the choice of the next lot.
void CHouseSelectMap::Reset()
{
    mLevelPending = 0;
    // Wii: EEngine::SetCurrentLevel, inlined on PS2.
    ((ERLevel **)_pEngine)[8] = mLevel;
    WeatherManager *weather = GetWeatherManager();
    if (_globals.mEnableNewMainMenu) {
        if (weather->IsSuspended())
            weather->Resume(mTime);
        else
            weather->SetCurrentTime(mTime);
        weather->SetLevelData(s_lots[mLot].mLot);
        weather->SetForceRain(true);
        SetLightningSpeedMultiplier(weather, 1.0f);
        SetLightningRateMultiplier(weather, 75.0f / mTimeSpeed);
        mLevel->CreateMidLotObjects();
        mLevel->SetDayNightLightTable(_globals.GetHouseLightingSequence(s_lots[mLot].mLot));
    } else {
        mLevel->SetDayNightLightTable(_globals.GetDefaultLightingSequence());
    }
    mLevel->SetSunYawOffset(0.0f);
    if (!_globals.mEnableNewMainMenu) {
        EIDirLight *sun = (EIDirLight *)mLevel->GetSun();
        sun->SetDir(EVec3(0.5773f, 0.5773f, -0.5773f));
        sun->SetColor(EVec3(1.0f, 1.0f, 1.0f));
        sun->SetIntensity(1.5f);
        EIDirLight *moon = (EIDirLight *)mLevel->GetMoon();
        moon->SetDir(EVec3(0.5773f, 0.5773f, -0.5773f));
        moon->SetColor(EVec3(1.0f, 1.0f, 1.0f));
        moon->SetIntensity(0.0f);
        EILight *ambient = mLevel->GetSunAmbient();
        ambient->SetColor(EVec3(0.9f, 0.9f, 1.0f));
        ambient->SetIntensity(0.3f);
        mLevel->mGroundHeight = 1.0f;
    }
    mLevel->SetRoomCount(1);
    CreatedLightingEntry entry;
    mLevel->OutsideLightsInit(mHour, entry);
    mLevel->ResetLightLocations();
    mLevel->InitializeLightingGrid();
    if (!_globals.mEnableNewMainMenu)
        mLevel->Update();
    CameraDirector *director = _globals.mCameraDirector;
    if (director) {
        _globals.SetCameraDirector(director);
        director->RegisterCurrentCamera(mCamera, true);
        director->Enable();
        if (!_globals.mEnableNewMainMenu) {
            director->StartAnim((int)0xBA7C00F0, false, false);
        } else {
            EVec3 up(0.0f, 0.0f, 1.0f);
            mCamera->SetAnimationMode((CameraAnimationMode)4, 0, 0, true);
            mCamera->ForcePosition(s_lots[mLot].mEye, s_lots[mLot].mTarget, up);
        }
    }
    if (_globals.mEnableNewMainMenu) {
        if (mDatasetID) {
            _datasetman.EResourceManager::DelRef(mDatasetID, (EResourceManager::DelRefMode)0);
            mDatasetID = 0;
        }
        if (mNumLots > 1) {
            do {
                mNextLot = rand() % mNumLots;
            } while (mNextLot == mLot);
        }
        mNextDatasetPending = 0;
        mShowTime = 15.0f;
        mNextLevelPending = 0;
    }
}

void CHouseSelectMap::DeallocateNextLot()
{
    if (mNextDatasetID) {
        _datasetman.DelRefAsync(mNextDatasetID, (EResourceManager::DelRefMode)0);
        mNextDatasetID = 0;
        mNextDatasetPending = 0;
    }
    if (mNextLevel) {
        mNextLevel = 0;
        mNextLevelPending = 0;
    }
    if (mNextLevelID)
        _levelman.DelRefAsync(mNextLevelID, (EResourceManager::DelRefMode)1);
}

void CHouseSelectMap::UpdateController()
{
}

// The dataset first, then the level: at once when it is in memory, or polled until it is.
bool CHouseSelectMap::UpdateLoad()
{
    if (mDatasetPending && mDatasetID) {
        if (_datasetman.GetRef(mDatasetID)) {
            mDatasetPending = 0;
            mLevel = (ERLevel *)_levelman.EResourceManager::AddRefAsync(mLevelID);
            if (mLevel) {
                LoadingScreenStateMachine::LoadFinishing();
                Reset();
                return true;
            }
            mLevelPending = 1;
        } else {
            return false;
        }
    }
    if (mLevelPending && mLevel == 0) {
        mLevel = (ERLevel *)_levelman.GetRef(mLevelID);
        if (mLevel) {
            Globs::pWeatherManager->SetToDefaultWeather();
            LoadingScreenStateMachine::LoadFinishing();
            Reset();
            return true;
        }
        return false;
    }
    return true;
}

void CHouseSelectMap::Update()
{
    if (!UpdateLoad())
        return;
    if (mLevel) {
        if (!_globals.mEnableNewMainMenu) {
            if (!mModel)
                mModel = (ERModel *)_modelman.GetRef(0x163A9963);
            if (!mAnim)
                mAnim = (ERAnim *)_animman.GetRef(0xD5719246);
            if (!mCharacter)
                mCharacter = (ERCharacter *)_characterman.GetRef(0x163A9963);
            if (mModel && mAnim && mCharacter && !mInstance) {
                mObjectModel = new ISimsObjectModel;
                mInstance = mObjectModel;
                mLevel->InsertInstance(mObjectModel, 0);
                mObjectModel->InsertSubModelsInHouse(mLevel);
                EAnimController *controller = &mObjectModel->mAnimController;
                mObjectModel->SetModel(0x163A9963, false, 0, controller);
                mObjectModel->Create(0, 0);
                controller->Init(0x163A9963, (eAnimatedObjectType)1, 0);
                controller->SetModelScaler(mModel->mScale);
                controller->SetTrackAnim((eTrackFlags)0x200ff, 0xD5719246, -1, -1.0f, 0);
                SetGlobalSpeed(controller, 1.0f);
                SetPostComputeCallback(controller, 0, (u32)this);
                mAnimController = controller;
            }
            if (mObjectModel) {
                _gamedt = _dt;
                EAnimController *controller = &mObjectModel->mAnimController;
                if (controller)
                    controller->SetAllTrackSpeed(mPlaying ? 1.0f : 0.0f);
                mObjectModel->UpdateAnim(&mAnimDef);
            }
        }
        if (_globals.mCameraDirector) {
            EAnimController *controller = &_globals.mCameraDirector->mAnimator;
            if (controller)
                controller->SetAllTrackSpeed(mPlaying ? 1.0f : 0.0f);
            _globals.mCameraDirector->Update();
        }
        WeatherManager *weather = GetWeatherManager();
        if (_globals.mEnableNewMainMenu) {
            f32 seconds = mPlaying ? _dt * mTimeSpeed : 0.0f;
            mTimeStep = seconds;
            s16 hours = (s16)(seconds * (1.0f / 3600.0f));
            f32 left = seconds - hours * 3600.0f;
            s16 minutes = (s16)(left * (1.0f / 60.0f));
            left -= minutes * 60.0f;
            s16 rest = (s16)left;
            mHour += hours + minutes * (1.0f / 60.0f) + rest * (1.0f / 3600.0f);
            while (mHour >= 24.0f)
                mHour -= 24.0f;
            mTime.AddTime(0, 0, 0, hours, minutes, rest);
            weather->SetShaderDT(_dt);
            weather->Update(mTime);
            CreatedLightingEntry entry;
            mLevel->OutsideLightsUpdate(mHour, entry, true);
            mLevel->Update();
        } else {
            mTimeStep = mPlaying ? _dt * (mTimeSpeed * (1.0f / 3600.0f)) : 0.0f;
            mHour += mTimeStep;
            while (mHour >= 24.0f)
                mHour -= 24.0f;
            CreatedLightingEntry entry;
            mLevel->OutsideLightsUpdate(mHour, entry, false);
            mLevel->Update();
        }
    }
    UpdateController();
    UpdateNextLotLoad();
}

inline void CHouseSelectMap::ResetToNextLot()
{
    mNextLevelPending = 0;
    mLevel = mNextLevel;
    mNextLevel = 0;
    mLevelID = mNextLevelID;
    mNextLevelID = 0;
    mDatasetID = mNextDatasetID;
    mNextDatasetID = 0;
    mLot = mNextLot;
    mNextLot = 0;
    Reset();
}

// The slideshow: 15 seconds of a lot, a fade, then the next lot's dataset and level.
void CHouseSelectMap::UpdateNextLotLoad()
{
    if (mNumLots < 2 || mSlideshowPaused)
        return;
    switch (mSlideshowState) {
    case 0:
        if (mShowTime > 0.0f) {
            mShowTime -= _dt;
            if (mShowTime <= 0.0f) {
                mFader.FadeActivate();
                mFader.FadeIn(0.75f);
                mSlideshowState = 1;
                mShowTime = 0.0f;
            }
        }
        break;
    case 1:
        mFader.FadeUpdate(_dt);
        if (mFader.IsFadedIn()) {
            GetWeatherManager()->Suspend();
            DeallocateCurrentLot();
            mSlideshowState = 2;
        }
        break;
    case 2:
        mFader.FadeUpdate(_dt);
        mNextDatasetID = LoadHousePreloadDataset(s_lots[mNextLot].mLot, "");
        mNextDatasetPending = 1;
        mNextLevelPending = 0;
        mSlideshowState = 3;
        break;
    case 3:
        mFader.FadeUpdate(_dt);
        if (mNextDatasetPending) {
            if (mNextDatasetID) {
                if (!_datasetman.GetRef(mNextDatasetID))
                    break;
                mNextDatasetPending = 0;
                const char *name = GetHouseNameText(s_lots[mNextLot].mLot);
                mNextLevelID = _globals.GetHouseLevelId(name);
                mNextLevel = (ERLevel *)_levelman.EResourceManager::AddRefAsync(mNextLevelID);
                if (mNextLevel) {
                    ResetToNextLot();
                    mFader.FadeOut(1.25f);
                    mSlideshowState = 4;
                } else {
                    mNextLevelPending = 1;
                }
            } else {
                mNextDatasetPending = 0;
                const char *name = GetHouseNameText(s_lots[mNextLot].mLot);
                mNextLevelID = _globals.GetHouseLevelId(name);
                mNextLevel = (ERLevel *)_levelman.EResourceManager::AddRefAsync(mNextLevelID);
                if (mNextLevel) {
                    ResetToNextLot();
                    mFader.FadeOut(1.25f);
                    mSlideshowState = 4;
                } else {
                    mNextLevelPending = 1;
                }
            }
        }
        if (!mNextLevel && mNextLevelPending && mNextLevelID) {
            mNextLevel = (ERLevel *)_levelman.GetRef(mNextLevelID);
            if (mNextLevel) {
                ResetToNextLot();
                mFader.FadeOut(1.25f);
                mSlideshowState = 4;
            }
        }
        break;
    case 4:
        mFader.FadeUpdate(_dt);
        if (mFader.IsFadedOut()) {
            mSlideshowState = 0;
            mShowTime = 15.0f;
            mFader.FadeDeactivate();
        }
        break;
    }
}

void CHouseSelectMap::Draw(ERC *rc)
{
    if (!_globals.mEnableNewMainMenu && (!mModel || !mAnimController))
        return;
    if (mLevel && mCamera) {
        f32 aspect = _pGfx->SetScreenAspect(4.0f / 3.0f);
        mCamera->UpdateWin();
        mCamera->GetWin()->Select(rc);
        mLevel->Draw(rc);
        _pGfx->SetScreenAspect(aspect);
    }
    if (mFader.IsActive()) {
        _globals.mDefaultShader->Select(rc, 0);
        rc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                 EVec4(0.0f, 0.0f, 0.0f, mFader.GetFadeOpacity()), 0.0f);
    }
}
