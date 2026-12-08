#include "game/statemachine/LiveModeChangeHouseStateMachine.h"
#include "game/statemachine/ProfileLoadStages.h"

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
