#include "game/ui/targets/tsc5/CHouseSelectMap.h"
#include "engine/manager/EDatasetManager.h"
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
