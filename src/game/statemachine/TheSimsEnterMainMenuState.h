#ifndef GAME_STATEMACHINE_THESIMSENTERMAINMENUSTATE_H
#define GAME_STATEMACHINE_THESIMSENTERMAINMENUSTATE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

// Wii: TheSimsEnterMainMenuState. PS2 vtable 0x4BF370; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class TheSimsEnterMainMenuState : public StateMachineState {
public:
    int field_0x1c;     // 0x1c  not touched by the code read so far
    // Startup builds the main menu dataset's name and id (Wii +0x1C and +0x20).
    u32 mMenuId;        // 0x20
    char mMenuName[0x40]; // 0x24  "mainmenu", or "mainmenualt" with enable_new_main_menu

    // Inlined on PS2 (TheSimsStateMachine::Startup).
    TheSimsEnterMainMenuState() : StateMachineState(8, -1)
    {
        field_0x1c = 0;
        mMenuId = 0;
    }

    virtual ~TheSimsEnterMainMenuState();
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);
    virtual void DrawTopmost(ERC *erc);
};

#endif
