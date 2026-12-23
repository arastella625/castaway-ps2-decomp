#include "game/statemachine/TheSimsMainMenuState.h"
#include "game/GameData.h"
#include "common/EGlobal.h"
#include "common/HDDThread.h"
#include "game/AptViewer.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EVibrate.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"
#include "game/ui/targets/tsc5/MMUTarget.h"
#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/statemachine/UIObjectBase.h"

TheSimsMainMenuState::~TheSimsMainMenuState()
{
}

void TheSimsMainMenuState::Draw(ERC *erc)
{
}

// Wii: SetPriorityHigh, ClearPlayerCheats (inlined), then StateMachineState::Startup.
void TheSimsMainMenuState::Startup()
{
    g_hddThread.SetPriorityHigh();
    _globals.ClearPlayerCheats();
}

// Wii also resets the unmapped controller read first.
void TheSimsMainMenuState::Shutdown()
{
    delete _gd.mMainMenuUI;
    _gd.mMainMenuUI = 0;
}

// Wii also calls StateMachineState::Reset (empty), clears the listen flag and calls
// AptViewer::SetUnmappedControllerRead; PS2 maps the player to pad 0 instead, and stops the
// rumble without the null test.
void TheSimsMainMenuState::Reset()
{
    if (!_globals.field_0x4b8)
        _gd.GamePlayReset();
    _gd.field_0x90 = 0;
    _pCtrlMan->UnmapPlayer();
    _globals.mAptViewer->SetUseButtonFilters(false);
    _gpAptViewer->AllowControllerReading(true);
    _pCtrlMan->MapPlayerToController(0);
    _globals.mVibrate->StopAllVibration();
    _gd.SetGameState(1);
    if (!_globals.field_0x4b8) {
        if (Globs::pNghResFile)
            Globs::pNghResFile->reset();
        if (!_gd.mMainMenuUI)
            _gd.mMainMenuUI = new MMUTarget;
        _gd.field_0x40 = 0;
        _globals.SetUIDrawEnable(1);
        _globals.SetUIUpdateEnable(1);
        LoadingScreenStateMachine::LoadFinishingInline();
    }
}

void TheSimsMainMenuState::LeavingMainMenuCleanup() const
{
    delete _gd.mMainMenuUI;
    _gd.mMainMenuUI = 0;
    delete _gd.field_0x58;
    _gd.field_0x58 = 0;
}
