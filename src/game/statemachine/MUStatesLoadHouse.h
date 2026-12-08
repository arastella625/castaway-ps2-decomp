#ifndef GAME_STATEMACHINE_MUSTATESLOADHOUSE_H
#define GAME_STATEMACHINE_MUSTATESLOADHOUSE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

// Wii: MUStatesLoadHouse. PS2 vtable 0x4BEE70; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class MUStatesLoadHouse : public StateMachineState {
public:
    int mStage2;                 // 0x1c  Reset clears it

    virtual ~MUStatesLoadHouse();
    virtual void Reset();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);
};

#endif
