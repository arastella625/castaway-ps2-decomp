#ifndef GAME_STATEMACHINE_LIVEMODEINITSTATE_H
#define GAME_STATEMACHINE_LIVEMODEINITSTATE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

// Wii: LiveModeInitState. PS2 vtable 0x4BF0A8; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class LiveModeInitState : public StateMachineState {
public:
    virtual ~LiveModeInitState();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);
};

#endif
