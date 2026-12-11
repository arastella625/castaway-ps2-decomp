#ifndef GAME_STATEMACHINE_CHANGEHOUSELOADHOUSE_H
#define GAME_STATEMACHINE_CHANGEHOUSELOADHOUSE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

// Wii: ChangeHouseLoadHouse. PS2 vtable 0x4BEF00; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class ChangeHouseLoadHouse : public StateMachineState {
public:
    int field_0x1c; // 0x1c  Wii +0x1c, the first word after the base; Reset clears it

    // Inlined on PS2, in the machine's Startup.
    ChangeHouseLoadHouse(int id) : StateMachineState(id, -1) { field_0x1c = 0; }
    virtual ~ChangeHouseLoadHouse();
    virtual void Reset();
    virtual void Update(float seconds);
};

#endif
