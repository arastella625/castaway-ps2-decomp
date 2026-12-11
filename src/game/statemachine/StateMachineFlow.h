#ifndef GAME_STATEMACHINE_STATEMACHINEFLOW_H
#define GAME_STATEMACHINE_STATEMACHINEFLOW_H

#pragma interface

#include "game/statemachine/StateMachine.h"

// Wii: StateMachineFlow, the base of the front-end and in-game flow states. It adds no fields;
// its statics m_stateRequest, m_stateCurrent and m_stateLast hold the requested flow state.
// PS2 vtable 0x4BF5F8, stored by its destructor and by TheSimsMainMenuState's.
class StateMachineFlow : public StateMachine {
public:
    enum eGameState { };

    // Declared only, so that subclasses with no constructor written here still compile.
    StateMachineFlow();
    StateMachineFlow(int id, int param); // 0x271670
    // Out of line: the destructors of its subclasses call it (0x26B728).
    virtual ~StateMachineFlow();

    // The requested flow state; PS2 inlines the Wii's SetFlowRequest as a store to it
    // (KBXTarget::EndDialog). game/simulator/core/cXObjectPrims.cpp has its own view of the
    // class, from before this header, with our name sFlowRequest.
    static int m_stateRequest; // 0x492908
    static int m_stateCurrent; // 0x49290C
    static int m_stateLast;    // 0x492910
    // Wii: IsFlowRequestPending, GetFlowRequest and AcceptFlowRequest, inlined on PS2
    // (PreGameSetupState::Update).
    static bool IsFlowRequestPending() { return m_stateRequest != m_stateCurrent; }
    static int GetFlowRequest() { return m_stateRequest; }
    static void AcceptFlowRequest()
    {
        m_stateLast = m_stateCurrent;
        m_stateCurrent = m_stateRequest;
    }
    static void SetFlowRequest(eGameState state) { m_stateRequest = state; }
};

#endif
