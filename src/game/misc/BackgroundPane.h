#ifndef GAME_MISC_BACKGROUNDPANE_H
#define GAME_MISC_BACKGROUNDPANE_H

#pragma interface

#include "game/misc/IconItem.h"
#include "game/misc/TextItem.h"
#include "game/misc/WrapperPaneBase.h"

// Wii: BackgroundPane, a full-screen picture with some icons and texts. PS2 vtable 0x4BEB60; its
// destructor (0x271750) is the compiler's own.
class BackgroundPane : public WrapperPaneBase {
public:
    // Wii: a function; inlined on PS2 (the logo and nunchuck states' Startups).
    BackgroundPane(int a, int items, int icons, int texts) : WrapperPaneBase(a, items)
    {
        WrapperPaneBase::Startup();
        for (int i = 0; i < icons; i++)
            AddItem(new IconItem);
        for (int i = 0; i < texts; i++)
            AddItem(new TextItem);
    }
};

#endif
