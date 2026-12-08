#ifndef GAME_SIMULATOR_CORE_UIDIALOG_H
#define GAME_SIMULATOR_CORE_UIDIALOG_H

// The vtable stays an external symbol, so the rebuild links to the game's copy at 0x4CE690.
#pragma interface

#include "common/types.h"
#include "game/simulator/core/Interaction.h"

// Wii: UIDialog, a dialog the tree primitives open. The slot order is EdithDialogPrimitive's
// vtable (0x4BBD10), whose last two slots are this class's functions. GCC 2.95 puts the vptr
// after the fields, at 0x90. PS2 offsets are the Wii constructor's less 4 (Wii's vptr is
// first): its five BString2 are at Wii 0x30 to 0x40, and the destructor frees them here at
// 0x2C to 0x3C, last first.
class UIDialog {
public:
    int mNumButtons;        // 0x00  Wii 0x04; the selection -1 means the last button. Name ours.
    u8 pad_0x4[0x28];       // 0x04
    BString2 field_0x2c;    // 0x2c  Wii 0x30
    BString2 field_0x30;    // 0x30  Wii 0x34
    BString2 field_0x34;    // 0x34  Wii 0x38
    BString2 field_0x38;    // 0x38  Wii 0x3C
    BString2 field_0x3c;    // 0x3c  Wii 0x40
    u8 pad_0x40[0x50];      // 0x40

    virtual ~UIDialog();                         // slot 0, 0x2BB530
    virtual void SelectionCallback(int selection); // slot 1, 0x2B8DA0
    virtual void ZeroInputCallback();            // slot 2, 0x2B8DA8
    virtual void DialogClosedCallback();         // slot 3, 0x2B8DB0

    void SpawnDialog(); // 0x2BB5B8, hands the dialog to _globals' G2DTarget
    void HideDialog();  // 0x2BB5E0, empties four of the strings and hides the G2D
};

#endif
