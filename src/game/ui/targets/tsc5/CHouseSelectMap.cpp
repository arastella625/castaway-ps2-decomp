#include "game/ui/targets/tsc5/CHouseSelectMap.h"
#include "common/EGlobal.h"
#include "engine/core/EEngine.h"
#include "engine/effects/EffectsManager.h"
#include "engine/manager/EAnimManager.h"
#include "engine/manager/ECharacterManager.h"
#include "engine/manager/EDatasetManager.h"
#include "engine/manager/EModelManager.h"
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

// Wii's: 0x3566A0, the default weather.
void SetToDefaultWeather(WeatherManager *manager);

extern EEngine *_pEngine; // 0x4A0708

// What field_0x24 points at: only its destructor's slot, 5, is known. Name ours.
class HouseSelectLevelObject {
public:
    virtual void Slot0() = 0;
    virtual void Slot1() = 0;
    virtual void Slot2() = 0;
    virtual void Slot3() = 0;
    virtual void Slot4() = 0;
    virtual ~HouseSelectLevelObject();
};

// Wii's names for what the depth of field is turned off through.
class FrameEffect {
public:
    u32 pad_0x0[3];
    int mState; // 0x0c  Wii: GetEffectState. 1 is off already. Name ours.

    int GetEffectState() const { return mState; }
    void Enable(bool on); // 0x3E9798
};

class FrameEffectsManager {
public:
    FrameEffect *DepthOfFieldObject(); // 0x3E9EA8
};

class CameraDirector {
public:
    FrameEffectsManager *GetFrameEffectsManager(); // 0x3464F0
};

// The camera director at _globals +0x190, on Wii as well; GetCameraDirector's is at +0x1d0.
static inline CameraDirector *GetMapCameraDirector(EGlobal &globals)
{
    return *(CameraDirector **)&globals.field_0x188[8];
}

static inline bool IsNewMainMenuEnabled(const EGlobal &globals)
{
    return globals.mEnableNewMainMenu;
}

// Not matched: 3 of 87 words, v0 and v1 swapped in the first test of mEnableNewMainMenu. Tried:
// `!`, `== false`, a pointer to _globals, a local bool, an inline getter and an empty if with else.
#ifdef NON_MATCHING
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
            delete field_0x24;
            field_0x24 = 0;
            field_0x28 = 0;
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
#endif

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

// The dataset first, then the level: at once when it is in memory, or polled until it is.
bool CHouseSelectMap::UpdateLoad()
{
    if (mDatasetPending && mDatasetID) {
        if (_datasetman.GetRef(mDatasetID)) {
            mDatasetPending = 0;
            mLevel = _levelman.EResourceManager::AddRefAsync(mLevelID);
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
        mLevel = _levelman.GetRef(mLevelID);
        if (mLevel) {
            SetToDefaultWeather(Globs::pWeatherManager);
            LoadingScreenStateMachine::LoadFinishing();
            Reset();
            return true;
        }
        return false;
    }
    return true;
}
