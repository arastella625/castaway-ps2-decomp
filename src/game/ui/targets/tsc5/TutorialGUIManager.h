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
    enum TutorialUnlockIndex { };

    UIDialog mDialog; // 0x88  Wii 0xA4

    virtual ~TutorialGUIManager();             // 0x2E9B18
    virtual int GetVariable(const char *name); // 0x2E9C60, a char *
};
}

#endif
