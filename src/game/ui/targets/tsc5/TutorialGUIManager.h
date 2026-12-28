#ifndef GAME_UI_TARGETS_TSC5_TUTORIALGUIMANAGER_H
#define GAME_UI_TARGETS_TSC5_TUTORIALGUIMANAGER_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/UIDialog.h"
#include "game/statemachine/UIObjectBase.h"

namespace UISimulatorSupport {
// Wii: TutorialGUIManager, the tutorial hint movie. PS2 vtable 0x4D3D98: UIObjectBase's slots
// with its own destructor (0x2E9B18) and GetVariable. H2DTarget keeps one at 0xF0.
class TutorialGUIManager : public UIObjectBase {
public:
    enum TutorialUnlockIndex { kTutorialUnlock0 = 0 }; // Wii's name; the values are not read yet

    UIDialog mDialog; // 0x88  Wii 0xA4
    int mDialogOpen;                 // 0x11c  both callbacks clear it. Name ours.
    void (*mCallback)(int selection); // 0x120  told the choice, or -1 for a closed dialog. Name ours.

    void DialogSelectionCallback(int selection); // 0x2E9DB8, Wii's name
    // Shows a tutorial once: each has a flag in the family's unlocks.
    void TryCreateTutorialDialog(TutorialUnlockIndex index, char *title, char *body, bool a, bool b,
                                 void (*callback)(int)); // 0x2DC8B0
    void DialogClosedCallback();                 // 0x2E9E00

    TutorialGUIManager();                      // 0x2DC370
    virtual ~TutorialGUIManager();             // 0x2E9B18
    virtual int GetVariable(const char *name); // 0x2E9C60, a char *
};
}

#endif
