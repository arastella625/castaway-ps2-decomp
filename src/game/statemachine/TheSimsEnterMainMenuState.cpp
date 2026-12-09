#include "game/statemachine/TheSimsEnterMainMenuState.h"
#include "common/EGlobal.h"
#include "game/GameData.h"
#include "engine/utility/EVibrate.h"
#include "engine/resource/EResourceLoader.h"
#include "engine/manager/EDatasetManager.h"
#include "common/StringFunctions.h"

TheSimsEnterMainMenuState::~TheSimsEnterMainMenuState()
{
}

void TheSimsEnterMainMenuState::Shutdown()
{
}

void TheSimsEnterMainMenuState::Draw(ERC *erc)
{
}

void TheSimsEnterMainMenuState::DrawTopmost(ERC *erc)
{
}

// Wii calls StateMachineState::Startup (empty) first.
void TheSimsEnterMainMenuState::Startup()
{
    _pResLoader->FreeUnreferencedResources();
    if (_globals.mEnableNewMainMenu) {
        Snprintf(mMenuName, 0x40, "mainmenualt");
    } else {
        Snprintf(mMenuName, 0x40, "mainmenu");
    }
    mMenuId = EResourceManager::CalcId(mMenuName, true);
    if (_datasetman.IsValid(mMenuId)) {
        _datasetman.AddRefAsyncIfNotLoaded(mMenuName);
    } else {
        mMenuId = 0;
    }
}

// Wii calls StateMachineState::Reset (empty) first.
void TheSimsEnterMainMenuState::Reset()
{
    if (_globals.mVibrate) {
        _globals.mVibrate->StopAllVibration();
    }
    SetStage(0);
    _gd.StageInitTiming(0, 7);
    _gd.SetAuthorMode(false);
    _gd.field_0x74 = 0;
}
