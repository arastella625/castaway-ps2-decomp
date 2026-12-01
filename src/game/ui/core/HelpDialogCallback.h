#ifndef GAME_UI_CORE_HELPDIALOGCALLBACK_H
#define GAME_UI_CORE_HELPDIALOGCALLBACK_H

#include "common/types.h"

// Wii: HelpDialogCallback, what HelpDialog::SpawnHelpDialog reports the player's choice to.
// Written for MSOTarget, its second base: the shop's secondary vtable (0x4D3840) has this one
// slot and no destructor. Only what that proves.
class HelpDialogCallback {
public:
    virtual void onHelpDialogSelection(int selection) = 0;
};

#endif
