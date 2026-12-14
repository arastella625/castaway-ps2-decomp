#ifndef GAME_STATEMACHINE_THESIMSENTERMAINMENUSTATE_H
#define GAME_STATEMACHINE_THESIMSENTERMAINMENUSTATE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

// Wii: TheSimsEnterMainMenuState. PS2 vtable 0x4BF370; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class TheSimsEnterMainMenuState : public StateMachineState {
public:
    virtual ~TheSimsEnterMainMenuState();
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);
    virtual void DrawTopmost(ERC *erc);
};

#endif
