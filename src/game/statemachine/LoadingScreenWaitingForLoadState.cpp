#include "game/statemachine/LoadingScreenWaitingForLoadState.h"

LoadingScreenWaitingForLoadState::~LoadingScreenWaitingForLoadState()
{
}

inline float LoadingScreenWaitingForLoadState::IsReadyToLoad()
{
    return ((LoadingScreenStateMachine *)GetStateMachine())->IsReadyToLoad();
}

// Wii: StateMachineState::Update first.
void LoadingScreenWaitingForLoadState::Update(float seconds)
{
    if (IsReadyToLoad() != 0.0f)
        OwnerSetNextState(2, 0.0f);
}
