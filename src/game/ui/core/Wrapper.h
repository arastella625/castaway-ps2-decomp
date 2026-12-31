#ifndef GAME_UI_CORE_WRAPPER_H
#define GAME_UI_CORE_WRAPPER_H

#pragma interface

#include "common/eastl.h"
#include "game/statemachine/UIObjectBase.h"

class WrapperPaneBase;

// Wii: Wrapper, a UI movie with its panes. Only what the states call is declared.
class Wrapper : public UIObjectBase {
public:
    const char *mName;     // 0x88
    UIObjectBase *mParent; // 0x8c  WrapperShutdown stops Flash's messages to it
    eastl::vector<WrapperPaneBase *, eastl::allocator> mPanes; // 0x90
    int field_0xa0;        // 0xa0
    int field_0xa4;        // 0xa4  WrapperDraw draws the panes' second layer while it is set

    // Wii: a function; inlined on PS2 (the logo and nunchuck states' Startups).
    Wrapper(const char *name) : mName(name), mParent(0), mPanes(eastl::allocator("Wrapper"))
    {
        field_0xa0 = 1;
        field_0xa4 = 1;
    }
    virtual ~Wrapper(); // 0x2717F0

    void WrapperStartup(UIObjectBase *parent); // 0x19CDD8
    // Adds a pane once and returns it.
    WrapperPaneBase *AddPane(WrapperPaneBase *pane);  // 0x19CDE8
    WrapperPaneBase *FindPane(WrapperPaneBase *pane); // 0x19CE60  the pane, or 0
    // Wii: WrapperShutdown; the logo and nunchuck states call it before deleting theirs.
    void WrapperShutdown(); // 0x19A590
    void WrapperDraw(ERC *erc); // 0x19A6A0
    void WrapperReset();    // 0x19CDE0; TheSimsWiiNunchuckRequiredState::Reset

    // Wii: the defaults the text items' Startups read (game/misc). PS2 inlines the getters.
    static class ERFont *s_pDefaultFont;  // 0x50A6BC
    static int s_defaultTextStyle;        // 0x50A6C0  an ItemStyle
    static f32 s_defaultTextFontSize;     // 0x50A6C4
    static int s_defaultMenuStyle;        // 0x50A6C8
    static f32 s_defaultMenuFontSize;     // 0x50A6CC
    static int s_defaultButtonStyle;      // 0x50A6D0
    static f32 s_defaultButtonFontSize;   // 0x50A6D4
    static void SetDefaultFont(class ERFont *font) { s_pDefaultFont = font; }
    static class ERFont *GetDefaultFont() { return s_pDefaultFont; }
    static int GetDefaultTextStyle() { return s_defaultTextStyle; }
    static f32 GetDefaultTextFontSize() { return s_defaultTextFontSize; }
    static int GetDefaultMenuStyle() { return s_defaultMenuStyle; }
    static f32 GetDefaultMenuFontSize() { return s_defaultMenuFontSize; }
    static int GetDefaultButtonStyle() { return s_defaultButtonStyle; }
    static f32 GetDefaultButtonFontSize() { return s_defaultButtonFontSize; }
};

#endif
