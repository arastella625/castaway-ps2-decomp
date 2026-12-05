#ifndef GAME_STATEMACHINE_LOADINGSCREENUPDATESTATE_H
#define GAME_STATEMACHINE_LOADINGSCREENUPDATESTATE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"
#include "game/statemachine/LoadingScreenStateMachine.h"

// Wii: LoadingScreenUpdateState. PS2 vtable 0x4BF210; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class LoadingScreenUpdateState : public StateMachineState {
public:
    virtual ~LoadingScreenUpdateState();
    virtual void Update(float seconds);
    virtual void DrawTopmost(ERC *erc);
};

#endif
