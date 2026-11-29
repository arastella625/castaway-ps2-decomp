#ifndef GAME_STATEMACHINE_THESIMSMAXISLOGOSTATE_H
#define GAME_STATEMACHINE_THESIMSMAXISLOGOSTATE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

// Wii: TheSimsMaxisLogoState. PS2 vtable 0x4BF400; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class TheSimsMaxisLogoState : public StateMachineState {
public:
    virtual ~TheSimsMaxisLogoState();
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);
};

#endif
