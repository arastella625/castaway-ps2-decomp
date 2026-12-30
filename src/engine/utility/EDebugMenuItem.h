#ifndef ENGINE_UTILITY_EDEBUGMENUITEM_H
#define ENGINE_UTILITY_EDEBUGMENUITEM_H

#pragma interface

#include "common/types.h"

enum EDebugMenuButton { EDebugMenuButton_Unnamed };

// Wii: EDebugMenuItem, the base of the debug menu's lines. PS2 vtable 0x506748.
class EDebugMenuItem {
public:
    int field_0x0; // 0x0
    int field_0x4; // 0x4
    // vptr           0x8

    EDebugMenuItem();                                  // 0x463538
    virtual void GetDescription(char *out, int size);  // 0x464650
    virtual void GetValue(char *out);                  // 0x464658
    virtual void ButtonPress(EDebugMenuButton button); // 0x464660
    virtual void ButtonPress(EDebugMenuButton button, f32 amount); // 0x464668
};

#endif
