#ifndef GAME_UI_CORE_SIMPLEOKDIALOG_H
#define GAME_UI_CORE_SIMPLEOKDIALOG_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/UIDialog.h"

// Wii: SimpleOkDialog, a UIDialog with one button. PS2 vtable 0x4C5408: its destructor
// (0x279DF0) stores it at +0x90 and the slots are UIDialog's four.
class SimpleOkDialog : public UIDialog {
public:
    // Cleared when a button is chosen. Wii 0xa0; bool is 4 bytes here, 1 on Wii. Name ours.
    bool mOpen; // 0x94

    virtual ~SimpleOkDialog();                    // 0x279DF0
    virtual void SelectionCallback(int selection); // 0x27A018
};

#endif
