#ifndef GAME_STATEMACHINE_CHANGEHOUSESAVEHOUSE_H
#define GAME_STATEMACHINE_CHANGEHOUSESAVEHOUSE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

// Wii: ChangeHouseSaveHouse. PS2 vtable 0x4BEF90; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class ChangeHouseSaveHouse : public StateMachineState {
public:
    // Inlined on PS2, in the machine's Startup.
    ChangeHouseSaveHouse(int id) : StateMachineState(id, -1) {}
    virtual ~ChangeHouseSaveHouse();
    virtual void Reset();
    virtual void Update(float seconds);
};

#endif
