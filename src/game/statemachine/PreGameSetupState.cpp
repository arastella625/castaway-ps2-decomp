#include "game/statemachine/PreGameSetupState.h"
#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/GameData.h"
#include "game/ESimsApp.h"
#include "game/UIDB.h"
#include "game/simulator/core/HoodManager.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "common/EGlobal.h"

// Wii: StateMachineState::Startup first. A new game fills in the Sim's and the family's
// default names; with GameData +0x74 set, family 1 is also moved into lot 1 and the flow goes
// to 6, otherwise to 9.
// The game has 134 words and ours 128; 121 differ in place, about 10 once aligned. The game
// loads a fresh 1 for SetSelectedFamily and the store after it, and keeps +0x74's value in s3 to
// compare with the resident's number; ours reuses one register for both. Comparing with the
// field itself gets the s3 but reloads it. Tried: bool, u8, long and reference locals for the
// value, both orders of the stores, a do-while (0) around them, and && for the nested ifs.
#ifdef NON_MATCHING
void PreGameSetupState::Startup()
{
    UIDB::UIDBSetString("Player1FirstName", _globals.GetNewUIString("default_player1_first_name", 0));
    UIDB::UIDBSetString("Player1LastName", _globals.GetNewUIString("default_player1_last_name", 0));
    UIDB::UIDBSetString("FamilyName", _globals.GetNewUIString("default_player1_last_name", 0));
    if (_globals.mEnableCas || _globals.InNPCEditorBasedToolMode())
        UIDB::UIDBSetInt("CAS_mode", 0);
    else
        UIDB::UIDBSetInt("CAS_mode", 6);
    if (_gd.field_0x74 == 1) {
        _app.SetStartLot(1);
        _gd.SetSelectedFamily(1);
        _globals.field_0x470 = 1;
        LotManager::InstanceOutOfLine()->LotEntered(1);
        UIDB::UIDBSetInt("CAS_lotnumber", 1);
        Family *family = GetNeighborhood()->GetFamily(1);
        if (!family)
            family = GetNeighborhood()->MakeNewFreePlayFamilyOutOfLine(1);
        Family *resident = GetNeighborhood()->GetFamilyInHouse(1);
        if (resident) {
            if (resident->GetNumber() != 1) {
                HoodManager::EvictFamily(1, true);
                resident = 0;
            }
        }
        if (!resident)
            HoodManager::MoveInFamily(1, family);
        SetFlowRequest((eGameState)6);
    } else {
        SetFlowRequest((eGameState)9);
    }
}
#endif

// Wii: StateMachineState::Update first. Create-a-Sim's result sends the flow to 9 or back to
// the owner. Each request waits for the loading screen to fade in before it is accepted.
void PreGameSetupState::Update(float seconds)
{
    int result = GetStateMachine()->GetReturnVal();
    if (result) {
        GetStateMachine()->ResetReturnVal();
        if (result == 2) {
            SetFlowRequest((eGameState)9);
        } else {
            LoadingScreenStateMachine::LoadFinishingInline();
            OwnerReturnFromState(1);
            return;
        }
    }
    if (IsFlowRequestPending()) {
        switch (GetFlowRequest()) {
        case 9:
            if (!LoadingScreenStateMachine::LoadInProgress()) {
                LoadingScreenStateMachine::StartingLoadInline(CLoadingScreen::TO_LOT);
            } else if (LoadingScreenStateMachine::IsFadedIn()) {
                AcceptFlowRequest();
                _globals.mTransitionLot = -1;
                _globals.SetUIUpdateEnable(0);
                _globals.SetUIDrawEnable(0);
                _gd.UseConfigOptions();
                _gd.PlayerEnterHouse();
                _gd.GotoLiveMode();
                OwnerSetNextState(13, 0.0f);
            }
            break;
        case 6:
            if (!LoadingScreenStateMachine::LoadInProgress()) {
                LoadingScreenStateMachine::StartingLoadInline(CLoadingScreen::TO_CAF);
            } else if (LoadingScreenStateMachine::IsFadedIn()) {
                AcceptFlowRequest();
                _globals.SetUIUpdateEnable(0);
                _globals.SetUIDrawEnable(0);
                OwnerCallState(11);
            }
            break;
        }
    }
}

void PreGameSetupState::Shutdown()
{
}

void PreGameSetupState::Draw(ERC *a)
{
}

void PreGameSetupState::Reset()
{
    _gd.SetBlackGraphicsBackgroundColor();
}
