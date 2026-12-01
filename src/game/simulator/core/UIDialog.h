#ifndef GAME_SIMULATOR_CORE_UIDIALOG_H
#define GAME_SIMULATOR_CORE_UIDIALOG_H

#include "common/types.h"

// Wii: UIDialog, a dialog the tree primitives open. The slot order is EdithDialogPrimitive's
// vtable (0x4BBD10), whose last two slots are this class's functions. GCC 2.95 puts the vptr
// after the fields, at 0x90. Only the first field is known.
class UIDialog {
public:
    int mNumButtons;        // 0x00  Wii 0x04; the selection -1 means the last button. Name ours.
    u8 pad_0x4[0x8c];       // 0x04

    virtual ~UIDialog();                         // slot 0, 0x2BB530
    virtual void SelectionCallback(int selection); // slot 1
    virtual void ZeroInputCallback();            // slot 2, 0x2B8DA8
    virtual void DialogClosedCallback();         // slot 3, 0x2B8DB0
};

#endif
