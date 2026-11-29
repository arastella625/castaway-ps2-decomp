#ifndef GAME_STATEMACHINE_THESIMSMEMCARDCHECKSTATE_H
#define GAME_STATEMACHINE_THESIMSMEMCARDCHECKSTATE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

// Wii: TheSimsMemCardCheckState. PS2 vtable 0x4BF490; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class TheSimsMemCardCheckState : public StateMachineState {
public:
    virtual ~TheSimsMemCardCheckState();
    virtual void Startup();
    virtual void Shutdown();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);
};

#endif
