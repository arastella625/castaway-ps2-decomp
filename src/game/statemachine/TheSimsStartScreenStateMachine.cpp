#include "game/statemachine/TheSimsStartScreenStateMachine.h"

TheSimsStartScreenStateMachine::~TheSimsStartScreenStateMachine()
{
}

// Wii calls StateMachine::Shutdown; PS2 inlines it to the status's ShutdownCurState.
void TheSimsStartScreenStateMachine::Shutdown()
{
    mStatus.ShutdownCurState();
    DeleteAllStates();
    s_pVars->Shutdown();
    delete s_pVars;
    s_pVars = 0;
}

void TheSimsStartScreenStateMachine::Update(float seconds)
{
    s_pVars->Update(seconds);
    StateMachine::Update(seconds);
}
