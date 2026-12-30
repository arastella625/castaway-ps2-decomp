#ifndef GAME_UI_CORE_HELPDIALOG_H
#define GAME_UI_CORE_HELPDIALOG_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/UIDialog.h"
#include "game/ui/core/HelpDialogCallback.h"

// Wii: HelpDialog, a titled UIDialog that reports to a HelpDialogCallback. PS2 vtable
// 0x4C5438: its destructor (0x279E18) stores it at +0x90, and the slots are UIDialog's four.
// Wii keeps the two flags at 0xa0 and 0xa1 and the callback at 0xa4; bool is 4 bytes here.
class HelpDialog : public UIDialog {
public:
    bool mConfig;                  // 0x94  Wii ResetConfigVariables clears it. Name ours.
    bool mOpen;                    // 0x98  cleared when a button is chosen. Name ours.
    HelpDialogCallback *mCallback; // 0x9c

    HelpDialog(); // 0x272230
    virtual ~HelpDialog();                         // 0x279E18
    virtual void SelectionCallback(int selection); // 0x279FD0

    // The title and body are the strings "<name>_title" and "<name>_body".
    // False when it is open already.
    bool SpawnHelpDialog(const char *name, HelpDialogCallback *callback, bool a, const char *b); // 0x279F30
    bool SpawnHelpDialog(const char *title, const char *body, HelpDialogCallback *callback, bool a,
                         const char *b); // 0x272378
};

#endif
