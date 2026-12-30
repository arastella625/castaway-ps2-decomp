#ifndef GAME_STATEMACHINE_NEIGHBORHOODSTATE_H
#define GAME_STATEMACHINE_NEIGHBORHOODSTATE_H

#pragma interface

#include "game/statemachine/StateMachineFlow.h"

// Wii: NeighborhoodState. PS2 vtable 0x4BEC78; the slots it overrides are the virtuals declared here.
class UIObjectBase;

class NeighborhoodState : public StateMachineFlow {
public:
    UIObjectBase *field_0x78; // 0x78  Shutdown deletes it
    int field_0x7c;           // 0x7c  Wii byte; Startup sets it

    // Inlined on PS2 (TheSimsStateMachine::Startup).
    NeighborhoodState(int id) : StateMachineFlow(id, 0x4E424844) { field_0x78 = 0; }

    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);
};

#endif
