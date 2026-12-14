#include "game/statemachine/MUStatesProcessRequests.h"
#include "game/statemachine/MUStateMachine.h"

MUStatesProcessRequests::~MUStatesProcessRequests()
{
}

// The simulator's machine, 'SIMS': paused while the memory unit works.
static const int kSimsMachine = 0x53494D53;

// Wii: StateMachineState::Update first. An operation that comes back with 2 succeeded, 1
// failed; then a pending request is taken up.
void MUStatesProcessRequests::Update(float seconds)
{
    int result = GetStateMachine()->GetReturnVal();
    if (result == 0) {
        field_0x1c = 0;
    } else if (result == 2) {
        MUStateMachine::m_result = 1;
        StateMachineManager::GetManager()->FindMachineById(kSimsMachine)->UnpauseUpdate();
        GetStateMachine()->ResetReturnVal();
        return;
    } else if (result == 1) {
        MUStateMachine::m_result = 2;
        StateMachineManager::GetManager()->FindMachineById(kSimsMachine)->UnpauseUpdate();
        GetStateMachine()->ResetReturnVal();
        return;
    }
    if (MUStateMachine::m_pendingRequest && MUStateMachine::m_pendingRequest < 3) {
        MUStateMachine::m_resultRequest = MUStateMachine::m_pendingRequest;
        MUStateMachine::m_pendingRequest = 0;
        StateMachineManager::GetManager()->FindMachineById(kSimsMachine)->PauseUpdate();
        switch (MUStateMachine::m_resultRequest) {
        case 1:
            OwnerCallState(1);
            break;
        case 2:
            StateMachineManager::GetManager()->FindMachineById(kSimsMachine)->UnpauseUpdate();
            OwnerCallState(2);
            break;
        }
    }
}
