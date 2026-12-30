#ifndef GAME_STATEMACHINE_PREGAMESETUPSTATE_H
#define GAME_STATEMACHINE_PREGAMESETUPSTATE_H

#pragma interface

#include "game/statemachine/StateMachineFlow.h"

// Wii: PreGameSetupState. PS2 vtable 0x4BECC0; the slots it overrides are the virtuals declared here.
class PreGameSetupState : public StateMachineFlow {
public:
    // Inlined on PS2 (TheSimsStateMachine::Startup).
    PreGameSetupState(int id) : StateMachineFlow(id, 0x46505355) {}

    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);
};

#endif
