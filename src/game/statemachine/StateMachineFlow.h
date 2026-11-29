#ifndef GAME_STATEMACHINE_STATEMACHINEFLOW_H
#define GAME_STATEMACHINE_STATEMACHINEFLOW_H

#pragma interface

#include "game/statemachine/StateMachine.h"

// Wii: StateMachineFlow, the base of the front-end and in-game flow states. It adds no fields;
// its statics m_stateRequest, m_stateCurrent and m_stateLast hold the requested flow state.
// PS2 vtable 0x4BF5F8, stored by its destructor and by TheSimsMainMenuState's.
class StateMachineFlow : public StateMachine {
public:
    // Out of line: the destructors of its subclasses call it (0x26B728).
    virtual ~StateMachineFlow();
};

#endif
