#ifndef GAME_STATEMACHINE_THESIMSMEMCARDCHECKSTATE_H
#define GAME_STATEMACHINE_THESIMSMEMCARDCHECKSTATE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

#include "game/statemachine/UIObjectBase.h"

// Wii: MemCardSaveLoad; its destructor (0x2C3AD8) is the one that names it. Only what the
// check state calls is declared, and the fields are not laid out.
class MemCardSaveLoad : public UIObjectBase {
public:
    u8 pad_0x88[0x134 - 0x88];

    MemCardSaveLoad(); // 0x2C3250
    virtual ~MemCardSaveLoad();
    // True in state 0xA (+0x11C) once screen 0x36 is gone. Name ours.
    bool IsDone();     // 0x2E0958
};

// Wii: TheSimsMemCardCheckState. PS2 vtable 0x4BF490; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class TheSimsMemCardCheckState : public StateMachineState {
public:
    MemCardSaveLoad *mUI;          // 0x1c  Update makes it, Shutdown deletes it

    // Inlined on PS2 (TheSimsStateMachine::Startup).
    TheSimsMemCardCheckState() : StateMachineState(3, -1) { mUI = 0; }

    virtual ~TheSimsMemCardCheckState();
    virtual void Startup();
    virtual void Shutdown();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);
};

#endif
