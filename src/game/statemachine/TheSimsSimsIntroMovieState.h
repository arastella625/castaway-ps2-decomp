#ifndef GAME_STATEMACHINE_THESIMSSIMSINTROMOVIESTATE_H
#define GAME_STATEMACHINE_THESIMSSIMSINTROMOVIESTATE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

// Wii: TheSimsSimsIntroMovieState. PS2 vtable 0x4BF3B8; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class TheSimsSimsIntroMovieState : public StateMachineState {
public:
    virtual ~TheSimsSimsIntroMovieState();
    virtual void Startup();
    virtual void Shutdown();
    virtual void Update(float seconds);
};

#endif
