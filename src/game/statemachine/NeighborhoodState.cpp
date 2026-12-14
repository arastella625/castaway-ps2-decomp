#include "game/statemachine/NeighborhoodState.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/ui/targets/tsc6/LSMTarget.h"
#include "game/GameData.h"
#include "game/ESimsApp.h"
#include "game/simulator/core/HoodManager.h"
#include "game/simulator/core/Neighborhood.h"
#include "common/EGlobal.h"
#include "engine/manager/EDatasetManager.h"

// The neighbourhood's dataset. EDatasetManager's AddRefAsync and DelRef by id only forward
// to EResourceManager's, and PS2 calls those directly.
static const u32 kNeighborhoodDataset = 0x776CDA75;

// Wii: StateMachineState::Startup first.
void NeighborhoodState::Startup()
{
    _datasetman.EResourceManager::AddRefAsync(kNeighborhoodDataset);
    field_0x78 = 0;
    field_0x7c = 1;
}

// Wii: StateMachineState::Shutdown last.
void NeighborhoodState::Shutdown()
{
    delete field_0x78;
    field_0x78 = 0;
    _datasetman.EResourceManager::DelRef(kNeighborhoodDataset, 1);
}

void NeighborhoodState::Reset()
{
}

void NeighborhoodState::Draw(ERC *a)
{
}

// Wii: StateMachineState::Update first. Once the dataset is in, the lot map opens; a flow
// request then loads the chosen lot and moves the selected family in.
void NeighborhoodState::Update(float seconds)
{
    if (field_0x7c) {
        if (!_datasetman.GetRef(kNeighborhoodDataset))
            return;
        field_0x7c = 0;
        field_0x78 = new LSMTarget;
        LoadingScreenStateMachine::LoadFinishingInline();
        _gd.SetBlackGraphicsBackgroundColor();
    }
    if (IsFlowRequestPending()) {
        if (!LoadingScreenStateMachine::LoadInProgress()) {
            LoadingScreenStateMachine::StartingLoadInline(CLoadingScreen::TO_LOT);
        } else if (LoadingScreenStateMachine::IsFadedIn()) {
            AcceptFlowRequest();
            _globals.SetUIUpdateEnable(0);
            _globals.SetUIDrawEnable(0);
            Family *family = GetNeighborhood()->GetFamily(_gd.GetSelectedFamily());
            if (family)
                HoodManager::MoveInFamily(_app.GetStartLot(), family);
            _gd.UseConfigOptions();
            _gd.PlayerEnterHouse();
            _gd.GotoLiveMode();
            OwnerSetNextState(13, 0.0f);
        }
    }
}
