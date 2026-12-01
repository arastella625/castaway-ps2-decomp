#include "game/statemachine/LiveModeInitState.h"
#include "game/statemachine/ProfileLoadStages.h"

LiveModeInitState::~LiveModeInitState()
{
}

// Wii calls StateMachineState::Shutdown first.
void LiveModeInitState::Shutdown()
{
    ProfileLoadStages_Log();
}

void LiveModeInitState::Draw(ERC *erc)
{
}
