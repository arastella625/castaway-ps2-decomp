#include "game/statemachine/TheSimsStartScreenStateMachine.h"

TheSimsStartScreenStateMachine::~TheSimsStartScreenStateMachine()
{
}

void TheSimsStartScreenStateMachine::Update(float seconds)
{
    s_pVars->Update(seconds);
    StateMachine::Update(seconds);
}
