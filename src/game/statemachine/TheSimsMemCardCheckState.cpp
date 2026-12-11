#include "game/statemachine/TheSimsMemCardCheckState.h"
#include "game/statemachine/UIObjectBase.h"
#include "common/EGlobal.h"
#include "game/AptViewer.h"
#include "engine/manager/EControllerManager.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"
#include "game/ui/targets/s2c/G2DTarget.h"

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

// Wii: a tail call to StateMachineState::Update; PS2 checks the memory card here instead.
void TheSimsMemCardCheckState::Update(float seconds)
{
    if (!mUI) {
        if (G2DTarget::m_bInitComplete && _globals.mG2D)
            mUI = new MemCardSaveLoad;
    } else if (mUI->IsDone()) {
        OwnerSetNextState(4, 0.0f);
    }
}

// Wii: StateMachineState::Draw first. A black screen.
void TheSimsMemCardCheckState::Draw(ERC *erc)
{
    _globals.mDefaultShader->Select(erc, 0);
    erc->Rect(EVec2(0.0f), EVec2(1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), _BLACK, 0.0f);
}
