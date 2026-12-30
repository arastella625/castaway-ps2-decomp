#ifndef GAME_UI_TARGETS_TSC5_PAZTARGET_H
#define GAME_UI_TARGETS_TSC5_PAZTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: sInitialSelectedItem_Root, a global the destructor saves the selected item in, so the
// menu opens on it next time.
extern int sInitialSelectedItem_Root; // 0x499C70

// Wii: PAZTarget, the pause menu (screen 0x33). PS2 vtable 0x4D34E0, which its destructor
// stores. Only the fields the destructor touches; Wii offsets are 0x1C more.
class PAZTarget : public UIObjectBase {
public:
    u32 pad_0x88[2];
    u32 mFilter;        // 0x90  Wii +0xAC, the Apt button filter
    int mSelectedItem;  // 0x94  Wii +0xB0, name ours

    static bool FlashScreenReady(); // 0x2E6C60
    PAZTarget(bool fromLiveMode);                                  // 0x2D34F8
    virtual ~PAZTarget();                                          // 0x2D3DF0
    virtual void SetVariable(const char *name, const char *value); // 0x2D3F70
    virtual int GetVariable(const char *name);                     // 0x2D4448, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2D4840, a u16 *
    // Update is UIObjectBase's on PS2; Wii's PAZTarget has its own.
};

#endif
