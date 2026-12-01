#ifndef GAME_UI_TARGETS_TSC5_TUTORIALGUIMANAGER_H
#define GAME_UI_TARGETS_TSC5_TUTORIALGUIMANAGER_H

#include "common/types.h"

namespace UISimulatorSupport {
// Wii: TutorialGUIManager, the tutorial hint movie. A UI object (PS2 vtable 0x4D3D98 has
// UIObjectBase's slots with its own destructor and GetVariable), not yet declared as one: only
// the functions decompiled so far, as plain members.
class TutorialGUIManager {
public:
    char *GetVariable(const char *name);
};
}

#endif
