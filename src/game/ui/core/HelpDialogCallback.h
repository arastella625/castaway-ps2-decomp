#ifndef GAME_UI_CORE_HELPDIALOGCALLBACK_H
#define GAME_UI_CORE_HELPDIALOGCALLBACK_H

#pragma interface

#include "common/types.h"

// Wii: HelpDialogCallback, what HelpDialog::SpawnHelpDialog reports the player's choice to.
// No fields, so the vptr is at 0; HelpDialog::SelectionCallback calls slot 0. A second base of
// several targets: MSOTarget's secondary vtable (0x4D3840) has this one slot and no
// destructor. Its own vtable is 0x4D38A8, which the targets that override nothing here store
// (KBXTarget, NV5Target); its one slot is the empty body at 0x2E2BD0 (Wii's is empty too).
class HelpDialogCallback {
public:
    virtual void onHelpDialogSelection(int selection); // 0x2E2BD0
};

#endif
