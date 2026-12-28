#include "game/statemachine/InLevelCreateASimState.h"
#include "game/UIDB.h"
#include "game/statemachine/LoadingScreenStateMachine.h"

// Wii calls CreateASimBaseState::Reset; PS2 inlines it.
void InLevelCreateASimState::Reset()
{
    _globals.TraceStallTimer("InLevelCreateASimState::Reset 1");
    ResetInline();
    _globals.TraceStallTimer("InLevelCreateASimState::Reset 2");
    _gd.PrepareSimData(UIDB::UIDBGetInt("CAS_neighborID"), 0);
    _globals.TraceStallTimer("InLevelCreateASimState::Reset 3");
}

// Once Create a Sim is done, returns 2 to the owner if the Sim was accepted and 1 if not.
void InLevelCreateASimState::Update(float seconds)
{
    CreateASimBaseState::Update(seconds);
    if (CASAccepted() || CASCanceled()) {
        if (!LoadingScreenStateMachine::LoadInProgress()) {
            LoadingScreenStateMachine::StartingLoadInline(CLoadingScreen::TO_LOT);
        } else if (LoadingScreenStateMachine::IsFadedIn()) {
            _gd.GotoLiveMode();
            _globals.SetUIUpdateEnable(0);
            _globals.SetUIDrawEnable(0);
            OwnerReturnFromState(CASAccepted() ? 2 : 1);
        }
    }
}
