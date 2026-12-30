#ifndef GAME_STATEMACHINE_PREGAMECREATEAFAMILYSTATE_H
#define GAME_STATEMACHINE_PREGAMECREATEAFAMILYSTATE_H

#pragma interface

#include "game/statemachine/CreateASimBaseState.h"

// Wii: PreGameCreateAFamilyState, Create a Family from the front end. PS2 vtable 0x4BED50,
// laid out like InLevelCreateASimState's: its Reset slot holds 0x270A90, which is the Wii's
// Reset with CreateASimBaseState::Reset inlined. The destructor (0x270998) is implicit.
class PreGameCreateAFamilyState : public CreateASimBaseState {
public:
    // Inlined on PS2 (TheSimsStateMachine::Startup).
    PreGameCreateAFamilyState(int id) : CreateASimBaseState(id) {}

    virtual void Reset();
    virtual void Update(float seconds);  // 0x26AC58, not written yet
};

#endif
