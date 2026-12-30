#ifndef GAME_UI_TARGETS_TSC5_PAZTARGET_H
#define GAME_UI_TARGETS_TSC5_PAZTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: sInitialSelectedItem_Root, a global the destructor saves the selected item in, so the
// menu opens on it next time.
extern int sInitialSelectedItem_Root; // 0x499C70

// Wii: PAZTarget, the pause menu (screen 0x33). PS2 vtable 0x4D34E0, which its destructor
// stores. Wii offsets are 0x1C more.
class PAZTarget : public UIObjectBase {
public:
    // One entry of the menu. Names ours; the shaders and strings are what Flash shows for it.
    struct Item {
        int mIndex;
        const char *mShaderName; // "PAZ_Shad_0" on
        u32 mShader;             // 0 for all but the first three
        const char *mTitle;
        u32 mAction;             // 0 to 10, what SetVariable does when it is picked
        int mCancelAction;       // 12 in every entry: cancel goes back to the game
    };

    bool mMovieExists;  // 0x88  set when the movie asks for "PAZ_exists"
    const Item *mItems; // 0x8c  Wii +0xA8
    u32 mFilter;        // 0x90  Wii +0xAC, the Apt button filter
    int mSelectedItem;  // 0x94  Wii +0xB0, name ours
    bool field_0x98;    // 0x98  "PAZ_LaunchFromLiveMode"

    static const Item sRootItems[9]; // 0x4D4200, Wii's name; Wii keeps it outside the class

    static bool FlashScreenReady(); // 0x2E6C60
    PAZTarget(bool fromLiveMode);                                  // 0x2D34F8
    virtual ~PAZTarget();                                          // 0x2D3DF0
    virtual void SetVariable(const char *name, const char *value); // 0x2D3F70
    virtual int GetVariable(const char *name);                     // 0x2D4448, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2D4840, a u16 *
    // Update is UIObjectBase's on PS2; Wii's PAZTarget has its own.
};

#endif
