#include "game/statemachine/StateMachineFlow.h"

StateMachineFlow::StateMachineFlow(int id, int param) : StateMachine(id, param)
{
}

// The body is StateMachine's inline destructor: the status stack, then the state list.
StateMachineFlow::~StateMachineFlow()
{
}
