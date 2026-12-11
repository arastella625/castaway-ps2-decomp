#ifndef GAME_STATEMACHINE_CHANGEHOUSEUNLOADHOUSE_H
#define GAME_STATEMACHINE_CHANGEHOUSEUNLOADHOUSE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

// Wii: ChangeHouseUnloadHouse. PS2 vtable 0x4BEF48; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class ChangeHouseUnloadHouse : public StateMachineState {
public:
    // Inlined on PS2, in the machine's Startup.
    ChangeHouseUnloadHouse(int id) : StateMachineState(id, -1) {}
    virtual ~ChangeHouseUnloadHouse();
    virtual void Reset();
    virtual void Update(float seconds);
};

#endif
