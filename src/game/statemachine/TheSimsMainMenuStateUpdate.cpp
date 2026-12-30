#include "game/statemachine/TheSimsMainMenuState.h"
#include "common/EGlobal.h"
#include "engine/core/EClockMan.h"
#include "game/CopyrightTime.h"
#include "game/GameData.h"
#include "game/UIDB.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/ui/targets/s2c/M2MTarget.h"
#include "game/ui/targets/tsc5/MMUTarget.h"

// Wii: StateMachineState::Update first. A state's return value goes back to the menu (1) or to
// state 8; after that the flow request says what the menu does: 0x21 opens the save screen for a
// new game, 0x22 and 0x23 close it, and 0xA, 0x32 and 0x31 leave the menu once the loading screen
// has faded in.
void TheSimsMainMenuState::Update(float seconds)
{
    _gd.CopyrightUpdate();
    if (_gd.field_0x8c)
        _gd.field_0x8c = 0;
    int result = GetStateMachine()->GetReturnVal();
    if (result) {
        GetStateMachine()->ResetReturnVal();
        if (result == 1) {
            Reset();
            return;
        }
        if (!_globals.field_0x4b8) {
            _gd.GamePlayShutdown();
        } else if (GetFlowRequest() == 0x2a) {
            SetFlowRequest((eGameState)0x32);
            return;
        }
        OwnerSetNextState(8, 0.0f);
        return;
    }
    if (IsFlowRequestPending()) {
        if (GetFlowRequest() == 1) {
            AcceptFlowRequest();
        } else if (GetFlowRequest() == 0x21) {
            AcceptFlowRequest();
            int family = -1;
            if (GetNeighborhood())
                family = GetNeighborhood()->GetNextUnusedFamilyNum();
            if (family > 0)
                _gd.SetSelectedFamily(family);
            if (!_gd.field_0x58) {
                UIDB::UIDBSetInt("PlayerNumber", 0);
                // The screen's full size; M2MTarget declares its first 0x1C4 bytes.
                _gd.field_0x58 = new (operator new(0x1cc)) M2MTarget;
            }
        } else if (GetFlowRequest() == 0x22) {
            AcceptFlowRequest();
            delete _gd.field_0x58;
            _gd.field_0x58 = 0;
            ((MMUTarget *)_gd.mMainMenuUI)->OnStartGameComplete(true);
        } else if (GetFlowRequest() == 0x23) {
            AcceptFlowRequest();
            delete _gd.field_0x58;
            _gd.field_0x58 = 0;
            ((MMUTarget *)_gd.mMainMenuUI)->OnStartGameComplete(false);
        } else if (GetFlowRequest() == 0xa) {
            if (!LoadingScreenStateMachine::LoadInProgress()) {
                LoadingScreenStateMachine::StartingLoadInline(CLoadingScreen::TO_CAS);
            } else if (LoadingScreenStateMachine::IsFadedIn()) {
                AcceptFlowRequest();
                delete _gd.mMainMenuUI;
                _gd.mMainMenuUI = 0;
                OwnerCallState(0x11);
            }
        } else if (GetFlowRequest() == 0x32) {
            if (!LoadingScreenStateMachine::LoadInProgress()) {
                LoadingScreenStateMachine::StartingLoadInline(CLoadingScreen::TO_PRE_GAME);
            } else if (LoadingScreenStateMachine::IsFadedIn()) {
                AcceptFlowRequest();
                LeavingMainMenuCleanup();
                OwnerCallState(0x10);
            }
        } else if (GetFlowRequest() == 0x31) {
            if (!LoadingScreenStateMachine::LoadInProgress()) {
                LoadingScreenStateMachine::StartingLoadInline(CLoadingScreen::TO_PRE_GAME);
            } else if (LoadingScreenStateMachine::IsFadedIn()) {
                AcceptFlowRequest();
                LeavingMainMenuCleanup();
                OwnerCallState(0xa);
            }
        }
    }
}
