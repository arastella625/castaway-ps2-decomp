#include "game/statemachine/TheSimsMemCardCheckState.h"
#include "game/statemachine/UIObjectBase.h"
#include "common/EGlobal.h"
#include "game/AptViewer.h"
#include "engine/manager/EControllerManager.h"

// Wii: StateMachineState::Startup, TRCStateMachine::Monitor(false, 0), the same UI calls, then
// OwnerSetNextState(4, 0). PS2 maps the player to pad 0 where the Wii starts the monitor,
// and does not change state.
void TheSimsMemCardCheckState::Startup()
{
    _pCtrlMan->MapPlayerToController(0);
    _globals.SetUIDrawEnable(1);
    _globals.SetUIUpdateEnable(1);
    _globals.mAptViewer->AllowControllerReading(true);
}

TheSimsMemCardCheckState::~TheSimsMemCardCheckState()
{
}

// Wii: a tail call to StateMachineState::Shutdown; PS2 frees the UI object instead.
void TheSimsMemCardCheckState::Shutdown()
{
    delete mUI;
    mUI = 0;
}
