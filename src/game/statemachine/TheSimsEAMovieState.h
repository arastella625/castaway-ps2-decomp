#ifndef GAME_STATEMACHINE_THESIMSEAMOVIESTATE_H
#define GAME_STATEMACHINE_THESIMSEAMOVIESTATE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

// Wii: TheSimsEAMovieState. PS2 vtable 0x4BF448; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class TheSimsEAMovieState : public StateMachineState {
public:
    int mUIDisabled;             // 0x1c  Shutdown turns UI update and draw back on when set

    // Inlined on PS2 (TheSimsStateMachine::Startup).
    TheSimsEAMovieState() : StateMachineState(4, -1) { mUIDisabled = 0; }

    virtual ~TheSimsEAMovieState();
    virtual void Startup();
    virtual void Shutdown();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);
};

#endif
