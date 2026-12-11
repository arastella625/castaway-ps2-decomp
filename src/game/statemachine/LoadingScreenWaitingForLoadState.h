#ifndef GAME_STATEMACHINE_LOADINGSCREENWAITINGFORLOADSTATE_H
#define GAME_STATEMACHINE_LOADINGSCREENWAITINGFORLOADSTATE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"
#include "game/statemachine/LoadingScreenStateMachine.h"

// Wii: LoadingScreenWaitingForLoadState. PS2 vtable 0x4BF258; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class LoadingScreenWaitingForLoadState : public StateMachineState {
public:
    // Inlined on PS2, in the machine's Startup.
    LoadingScreenWaitingForLoadState(int id) : StateMachineState(id, -1) {}
    virtual ~LoadingScreenWaitingForLoadState();
    virtual void Update(float seconds);

    // Wii: the owner's IsReadyToLoad as a float (it converts the unsigned flag); inlined.
    float IsReadyToLoad();
};

#endif
