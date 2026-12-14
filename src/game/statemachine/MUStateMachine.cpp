#include "game/statemachine/MUStateMachine.h"
#include "game/GameData.h"

MUStateMachine::~MUStateMachine()
{
}

// Wii calls StateMachine::Shutdown and then DeleteAllStates; PS2 has Shutdown inlined.
void MUStateMachine::Shutdown()
{
    mStatus.ShutdownCurState();
    DeleteAllStates();
}

// Wii: StateMachine::Reset, then SetNextState(0, 0.0f), both inlined on PS2.
void MUStateMachine::Reset()
{
    StateMachineState *state = FindStateById(0);
    if (state)
        mStatus.SetNextState(state, 0.0f);
}

void MUStateMachine::Update(float seconds)
{
    StateMachine::Update(seconds);
}

// Wii: return unless _gd's draw flag is set, then StateMachine::Draw (inlined on PS2).
void MUStateMachine::Draw(ERC *erc)
{
    if (_gd.mDrawTopmost) {
        if (IsEnabled())
            mStatus.DrawCurState(erc);
    }
}

// Only one request at a time, and only requests 1 and 2.
int MUStateMachine::MURequest(eMURequest request)
{
    int accepted = 0;
    if (m_pendingRequest == 0 && (unsigned)(request - 1) < 2) {
        m_pendingRequest = request;
        accepted = request;
        m_result = 0;
        m_resultRequest = 0;
    }
    return accepted;
}

int MUStateMachine::MUPollForResult(eMURequest request)
{
    int result = 0;
    if (m_resultRequest == request)
        result = m_result;
    return result;
}
