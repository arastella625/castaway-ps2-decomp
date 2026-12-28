#ifndef GAME_STATEMACHINE_THESIMSSIMSINTROMOVIESTATE_H
#define GAME_STATEMACHINE_THESIMSSIMSINTROMOVIESTATE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

// Wii: TheSimsSimsIntroMovieState. PS2 vtable 0x4BF3B8; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class TheSimsSimsIntroMovieState : public StateMachineState {
public:
    u32 pad_0x1c;                // 0x1c  
    int field_0x20;              // 0x20  Startup clears it (Wii: a byte at 0x20)
    int mUIDisabled;             // 0x24  Shutdown turns UI update and draw back on when set (Wii: byte 0x21)

    // Inlined on PS2 (TheSimsStateMachine::Startup).
    TheSimsSimsIntroMovieState() : StateMachineState(6, -1) { mUIDisabled = 0; }

    virtual ~TheSimsSimsIntroMovieState();
    virtual void Startup();
    virtual void Shutdown();
    virtual void Update(float seconds);
};

#endif
