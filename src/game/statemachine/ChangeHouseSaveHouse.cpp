#include "game/statemachine/ChangeHouseSaveHouse.h"
#include "game/statemachine/MUStateMachine.h"

ChangeHouseSaveHouse::~ChangeHouseSaveHouse()
{
}

// Wii calls StateMachineState::Reset and GetEORGlobals first.
void ChangeHouseSaveHouse::Reset()
{
    MUStateMachine::MURequest((MUStateMachine::eMURequest)2);
}

// Results 2 and 3 return 1 from this state; result 1 moves the owner on to state 2.
void ChangeHouseSaveHouse::Update(float seconds)
{
    int result = MUStateMachine::MUPollForResult((MUStateMachine::eMURequest)2);
    if (result) {
        if (result == 2 || result == 3)
            GetStateMachine()->OwnerReturnFromState(1);
        else if (result == 1)
            OwnerSetNextState(2, 0.0f);
    }
}
