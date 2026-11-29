#ifndef GAME_STATEMACHINE_THESIMSWIINUNCHUCKREQUIREDSTATE_H
#define GAME_STATEMACHINE_THESIMSWIINUNCHUCKREQUIREDSTATE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

class Wrapper;
class WrapperPaneBase;

// Wii: TheSimsWiiNunchuckRequiredState. PS2 vtable 0x4BF4D8; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class TheSimsWiiNunchuckRequiredState : public StateMachineState {
public:
    Wrapper * mWrapper;          // 0x1c  the movie; Shutdown shuts it down and deletes it
    WrapperPaneBase * mPane;     // 0x20  Reset shows its buttons

    virtual ~TheSimsWiiNunchuckRequiredState();
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);
};

#endif
