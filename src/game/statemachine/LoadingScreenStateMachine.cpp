#include "game/statemachine/LoadingScreenStateMachine.h"

LoadingScreenStateMachine::~LoadingScreenStateMachine()
{
    s_pSM = 0;
}

void LoadingScreenStateMachine::Update(float seconds)
{
    StateMachine::Update(seconds);
}

u32 LoadingScreenStateMachine::IsReadyToLoad() const
{
    return mReadyToLoad;
}

void LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode mode)
{
    if (s_pSM)
        s_pSM->StartLoad(mode, 0);
}
