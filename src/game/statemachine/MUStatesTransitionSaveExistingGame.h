#ifndef GAME_STATEMACHINE_MUSTATESTRANSITIONSAVEEXISTINGGAME_H
#define GAME_STATEMACHINE_MUSTATESTRANSITIONSAVEEXISTINGGAME_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

// Wii: MUStatesTransitionSaveExistingGame. PS2 vtable 0x4BEDE0; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class MUStatesTransitionSaveExistingGame : public StateMachineState {
public:
    int mStage2;                 // 0x1c  Reset clears it

    virtual ~MUStatesTransitionSaveExistingGame();
    virtual void Reset();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);
};

#endif
