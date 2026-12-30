#ifndef GAME_STATEMACHINE_THESIMSMEMCARDCHECKSTATE_H
#define GAME_STATEMACHINE_THESIMSMEMCARDCHECKSTATE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

#include "game/simulator/core/UIDialog.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: MemCardSaveLoad; its destructor (0x2C3AD8) is the one that names it. Only what the
// check state calls is declared, and the fields are not laid out.
class MemCardSaveLoad : public UIObjectBase, public UIDialog {
public:
    int mState; // 0x11c  name ours
    bool mCardInSlot[2]; // 0x120  names ours, both
    bool mHardDiskReady; // 0x128
    f32 field_0x12c;     // 0x12c  Update counts it down in seconds
    int field_0x130;     // 0x130

    MemCardSaveLoad(); // 0x2C3250
    virtual ~MemCardSaveLoad();                    // 0x2C3AD8
    virtual void SelectionCallback(int selection); // 0x2E0808
    virtual void ZeroInputCallback();              // 0x2E08D8
    virtual void DialogClosedCallback();           // 0x2E0938
    virtual void Update();                         // 0x2C3C38
    // Names ours. True when there is a card in a slot or a hard disk but no saved game yet
    // is the only case for 0; the second sets the state by it.
    bool CheckStorage();    // 0x2C40B8
    bool CheckStorageAgain(); // 0x2E0E08
    // True in state 0xA (+0x11C) once screen 0x36 is gone. Name ours.
    bool IsDone();     // 0x2E0958
    void SpawnNoSpaceDialog();     // 0x2E0998
    void SpawnUnformattedDialog(); // 0x2E0A70
    void SpawnNoFoldersDialog();   // 0x2E0B48
    void SpawnNoFilesDialog();     // 0x2E0C20
    void SpawnCheckingDialog();    // 0x2E0CF8
    void SpawnCardsFullDialog();   // 0x2C3E80
    void SpawnNoMemCardsDialog();  // 0x2C3FC0
    bool HaveCardsChanged();       // 0x2E0D98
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
