#ifndef GAME_STATEMACHINE_MUSTATESTRANSITIONAUTOSAVEEXISTING_H
#define GAME_STATEMACHINE_MUSTATESTRANSITIONAUTOSAVEEXISTING_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

// Wii: MUStatesTransitionAutoSaveExisting. PS2 vtable 0x4BEE28; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class MUStatesTransitionAutoSaveExisting : public StateMachineState {
public:
    int mSaveCalled;             // 0x1c  Update sets 1 when it calls the save state (3)

    // Inlined on PS2, in the machine's Startup.
    MUStatesTransitionAutoSaveExisting(int id) : StateMachineState(id, -1) {}
    virtual ~MUStatesTransitionAutoSaveExisting();
    virtual void Reset();
    virtual void Update(float seconds);
};

#endif
