#ifndef GAME_STATEMACHINE_CREATEASIMBASESTATE_H
#define GAME_STATEMACHINE_CREATEASIMBASESTATE_H

#pragma interface

#include "game/statemachine/StateMachineFlow.h"

// Wii: CreateASimBaseState. PS2 vtable 0x4BF568; the slots it overrides are the virtuals declared here.
class CreateASimBaseState : public StateMachineFlow {
public:
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);
};

#endif
