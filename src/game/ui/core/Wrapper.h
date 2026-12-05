#ifndef GAME_UI_CORE_WRAPPER_H
#define GAME_UI_CORE_WRAPPER_H

#include "game/statemachine/UIObjectBase.h"

// Wii: Wrapper, a UI movie with its panes. Only what the states call is declared.
class Wrapper : public UIObjectBase {
public:
    // Wii: WrapperShutdown; the logo and nunchuck states call it before deleting theirs.
    void WrapperShutdown(); // 0x19A590
    void WrapperReset();    // 0x19CDE0; TheSimsWiiNunchuckRequiredState::Reset

    // Wii: the defaults the text items' Startups read (game/misc). PS2 inlines the getters.
    static class ERFont *s_pDefaultFont;  // 0x50A6BC
    static int s_defaultTextStyle;        // 0x50A6C0  an ItemStyle
    static f32 s_defaultTextFontSize;     // 0x50A6C4
    static int s_defaultMenuStyle;        // 0x50A6C8
    static f32 s_defaultMenuFontSize;     // 0x50A6CC
    static int s_defaultButtonStyle;      // 0x50A6D0
    static f32 s_defaultButtonFontSize;   // 0x50A6D4
    static class ERFont *GetDefaultFont() { return s_pDefaultFont; }
    static int GetDefaultTextStyle() { return s_defaultTextStyle; }
    static f32 GetDefaultTextFontSize() { return s_defaultTextFontSize; }
    static int GetDefaultMenuStyle() { return s_defaultMenuStyle; }
    static f32 GetDefaultMenuFontSize() { return s_defaultMenuFontSize; }
    static int GetDefaultButtonStyle() { return s_defaultButtonStyle; }
    static f32 GetDefaultButtonFontSize() { return s_defaultButtonFontSize; }
};

#endif
