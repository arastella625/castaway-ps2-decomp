#ifndef GAME_STATEMACHINE_THESIMSMAINMENUSTATE_H
#define GAME_STATEMACHINE_THESIMSMAINMENUSTATE_H

#pragma interface

#include "game/statemachine/StateMachineFlow.h"

// Wii: TheSimsMainMenuState. PS2 vtable 0x4BF328; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class TheSimsMainMenuState : public StateMachineFlow {
public:
    // Inlined on PS2 (TheSimsStateMachine::Startup).
    TheSimsMainMenuState(int id) : StateMachineFlow(id, 0x464D4149) {}

    virtual ~TheSimsMainMenuState();
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);

    void LeavingMainMenuCleanup() const; // 0x271F38  Wii's name
};

#endif
