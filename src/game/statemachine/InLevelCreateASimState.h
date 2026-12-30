#ifndef GAME_STATEMACHINE_INLEVELCREATEASIMSTATE_H
#define GAME_STATEMACHINE_INLEVELCREATEASIMSTATE_H

#pragma interface

#include "game/statemachine/CreateASimBaseState.h"

// Wii: InLevelCreateASimState, Create a Sim entered from a lot. PS2 vtable 0x4BED08 (its
// Reset slot holds 0x270B38, whose markers name the class); the slots it overrides are the
// virtuals declared here. The destructor (0x2709C0) is implicit: it calls
// ~StateMachineFlow.
class InLevelCreateASimState : public CreateASimBaseState {
public:
    // Inlined on PS2 (TheSimsStateMachine::Startup).
    InLevelCreateASimState(int id) : CreateASimBaseState(id) {}

    virtual void Reset();
    virtual void Update(float seconds);  // 0x26AF28, not written yet
};

#endif
