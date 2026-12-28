#ifndef GAME_STATEMACHINE_URBZMODENEWGAMESTATE_H
#define GAME_STATEMACHINE_URBZMODENEWGAMESTATE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"

// Wii: UrbzModeNewGameState, which sets up a new game in stages. PS2 vtable 0x4BEBA0; the
// destructor (0x271718) is implicit.
class UrbzModeNewGameState : public StateMachineState {
public:
    // Inlined on PS2 (TheSimsStateMachine::Startup).
    UrbzModeNewGameState(int id) : StateMachineState(id, -1) {}

    virtual void Reset();               // 0x272168
    virtual void Update(float seconds); // 0x26E050, not written yet
};

#endif
