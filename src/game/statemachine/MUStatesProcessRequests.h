#ifndef GAME_STATEMACHINE_MUSTATESPROCESSREQUESTS_H
#define GAME_STATEMACHINE_MUSTATESPROCESSREQUESTS_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

// Wii: MUStatesProcessRequests. PS2 vtable 0x4BEEB8; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class MUStatesProcessRequests : public StateMachineState {
public:
    virtual ~MUStatesProcessRequests();
    virtual void Update(float seconds);
};

#endif
