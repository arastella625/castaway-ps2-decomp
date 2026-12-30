#include "game/statemachine/PreGameCreateAFamilyState.h"
#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/ui/core/OptionsRecon.h"
#include "game/ui/targets/cas/CAFTarget.h"

// Wii calls CreateASimBaseState::Reset; PS2 inlines it.
void PreGameCreateAFamilyState::Reset()
{
    ResetInline();
    _gd.PrepCreateAFamilyData(_globals.field_0x470);
}

// Create a Sim's answer goes back to the owner. A request for state 9 waits for the loading
// screen, then for the Create-a-Family screen to shut down, and enters the house.
void PreGameCreateAFamilyState::Update(float seconds)
{
    CreateASimBaseState::Update(seconds);
    if (CASAccepted() || CASCanceled()) {
        if (!LoadingScreenStateMachine::LoadInProgress())
            LoadingScreenStateMachine::StartingLoadInline(CLoadingScreen::TO_FREEPLAY);
        else if (LoadingScreenStateMachine::IsFadedIn()) {
            if (CASAccepted())
                OwnerReturnFromState(2);
            else if (CASCanceled())
                OwnerReturnFromState(1);
        }
    }
    if (IsFlowRequestPending()) {
        switch (GetFlowRequest()) {
        case 9:
            if (!LoadingScreenStateMachine::LoadInProgress()) {
                LoadingScreenStateMachine::StartingLoadInline(CLoadingScreen::TO_LOT);
            } else if (LoadingScreenStateMachine::IsFadedIn()) {
                if (_gd.mCAFTarget) {
                    if (!_gd.mCAFTarget->mFlags[11])
                        _gd.mCAFTarget->Shutdown();
                    if (_gd.mCAFTarget->IsShutdown()) {
                        AcceptFlowRequest();
                        delete _gd.mCAFTarget;
                        _gd.mCAFTarget = 0;
                        delete _gd.field_0x58;
                        _gd.field_0x58 = 0;
                        _globals.mOptionsRecon->field_0x10 = 0;
                        _globals.mTransitionLot = -1;
                        _globals.SetUIUpdateEnable(0);
                        _globals.SetUIDrawEnable(0);
                        _gd.UseConfigOptions();
                        _gd.PlayerEnterHouse();
                        _gd.GotoLiveMode();
                        OwnerSetNextState(13, 0.0f);
                    }
                }
            }
            break;
        }
    }
}
