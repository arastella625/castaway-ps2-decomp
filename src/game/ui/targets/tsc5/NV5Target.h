#ifndef GAME_UI_TARGETS_TSC5_NV5TARGET_H
#define GAME_UI_TARGETS_TSC5_NV5TARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/HelpDialogCallback.h"

// Wii: NV5Target, the build and buy catalog. As MSOTarget, a UIObjectBase with a
// HelpDialogCallback second base at 0x88: the destructor (0x2CEA70, not matched yet) stores
// vtables 0x4D35E0 at +0x84 and 0x4D38A8 at +0x88. The Wii vtable overrides all of
// UIObjectBase's slots but Draw; they are declared once their bodies are written. The fields
// are only the ones the functions decompiled so far touch.
class NV5Target : public UIObjectBase, public HelpDialogCallback {
public:
    u32 pad_0x8c[0xec];
    int mToolMode; // 0x43c Wii +0x4EA, a byte; InToolMode reads it

    void EnterToolMode(); // 0x2E4D18
    void ExitToolMode();  // 0x2E4D60
};

#endif
