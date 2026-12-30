#ifndef GAME_STATEMACHINE_INLEVELSTORYSTATE_H
#define GAME_STATEMACHINE_INLEVELSTORYSTATE_H

#pragma interface

#include "game/statemachine/InLevelBaseState.h"

// Wii: InLevelStoryState, a lot being played. PS2 vtable 0x4BF0F0: only its destructor (0x26F980,
// implicit) is its own.
class InLevelStoryState : public InLevelBaseState {
public:
    // Inlined on PS2 (TheSimsStateMachine::Startup).
    InLevelStoryState(int id) : InLevelBaseState(id) {}
};

#endif
