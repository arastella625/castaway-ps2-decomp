#ifndef GAME_STATEMACHINE_CHANGEHOUSEDEMOLISHHOUSE_H
#define GAME_STATEMACHINE_CHANGEHOUSEDEMOLISHHOUSE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

// Wii: ChangeHouseDemolishHouse. PS2 vtable 0x4BEFD8; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class ChangeHouseDemolishHouse : public StateMachineState {
public:
    // Inlined on PS2, in the machine's Startup.
    ChangeHouseDemolishHouse(int id) : StateMachineState(id, -1) {}
    virtual ~ChangeHouseDemolishHouse();
    virtual void Reset();
    virtual void Update(float seconds);
};

#endif
