#ifndef GAME_STATEMACHINE_NEIGHBORHOODSTATE_H
#define GAME_STATEMACHINE_NEIGHBORHOODSTATE_H

#pragma interface

#include "game/statemachine/StateMachineFlow.h"

// Wii: NeighborhoodState. PS2 vtable 0x4BEC78; the slots it overrides are the virtuals declared here.
class NeighborhoodState : public StateMachineFlow {
public:
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);
};

#endif
