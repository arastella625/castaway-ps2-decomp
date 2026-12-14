#include "game/statemachine/LiveModeChangeHouseStateMachine.h"
#include "game/statemachine/ChangeHouseDemolishHouse.h"
#include "game/statemachine/ChangeHouseSaveHouse.h"
#include "game/statemachine/ChangeHouseUnloadHouse.h"
#include "game/statemachine/ChangeHouseLoadHouse.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/statemachine/ProfileLoadStages.h"
#include "game/CameraDirector.h"
#include "game/GameData.h"
#include "common/EGlobal.h"

LiveModeChangeHouseStateMachine::~LiveModeChangeHouseStateMachine()
{
}

// Wii: StateMachine::Shutdown (inlined on PS2), DeleteAllStates, ProfileLoadStages_Log.
void LiveModeChangeHouseStateMachine::Shutdown()
{
    mStatus.ShutdownCurState();
    DeleteAllStates();
    ProfileLoadStages_Log();
}

void LiveModeChangeHouseStateMachine::Update(float seconds)
{
    StateMachine::Update(seconds);
}

// Wii: a tail call to StateMachine::Draw, inlined on PS2.
void LiveModeChangeHouseStateMachine::Draw(ERC *erc)
{
    if (IsEnabled())
        mStatus.DrawCurState(erc);
}

// Wii: StateMachine::Reset (empty), then SetNextState(0, 0), which PS2 inlines.
void LiveModeChangeHouseStateMachine::Reset()
{
    _gd.mDrawGameStates = 0;
    StateMachineState *state = FindStateById(0);
    if (state)
        mStatus.SetNextState(state, 0.0f);
    if (_globals.mCameraDirector)
        _globals.mCameraDirector->Reset();
}

// Wii: SetTransitioningNeighborID, inlined on PS2, then StateMachine::Startup (empty).
void LiveModeChangeHouseStateMachine::Startup()
{
    if (_globals.GetSelectedPerson())
        _globals.mTransitioningNeighbor = _globals.GetSelectedPerson()->GetNeighborID();
    ProfileLoadStages_Init();
    AddState(new ChangeHouseDemolishHouse(0));
    AddState(new ChangeHouseSaveHouse(1));
    AddState(new ChangeHouseUnloadHouse(2));
    AddState(new ChangeHouseLoadHouse(3));
}
