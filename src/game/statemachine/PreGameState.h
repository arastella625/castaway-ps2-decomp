#ifndef GAME_STATEMACHINE_PREGAMESTATE_H
#define GAME_STATEMACHINE_PREGAMESTATE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

// Wii: PreGameState. PS2 vtable 0x4BED98; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class PreGameState : public StateMachineState {
public:
    int field_0x1c; // 0x1c  Wii +0x1c, the first word after the base; Reset clears it

    // Inlined on PS2 (TheSimsStateMachine::Startup).
    PreGameState(int id) : StateMachineState(id, -1) {}

    virtual ~PreGameState();
    virtual void Reset();
    virtual void Update(float seconds);
};

#endif
