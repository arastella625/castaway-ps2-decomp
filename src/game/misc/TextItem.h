#ifndef GAME_MISC_TEXTITEM_H
#define GAME_MISC_TEXTITEM_H

#include "game/misc/TextBaseItem.h"

// Wii: the three text items differ only in the style and font size Startup takes from
// Wrapper's defaults. Their destructors are TextBaseItem's: an empty derived destructor
// stores no vptr of its own, so all three store 0x4B4640.

// PS2 vtable 0x4B4550 (its destructor 0x19C258 sits in slot 1).
class TextItem : public TextBaseItem {
public:
    // The Wii calls Startup and Reset; here the second is only the flags' store.
    TextItem() : TextBaseItem(0)
    {
        TextItem::Startup();
        mFlags = 1;
    }
    virtual void Startup();
};

// PS2 vtable 0x4B4460 (destructor 0x19C2F0).
class MenuItem : public TextBaseItem {
public:
    MenuItem();
    virtual void Startup();
};

// PS2 vtable 0x4B4370 (destructor 0x19C380).
class ButtonItem : public TextBaseItem {
public:
    ButtonItem();
    virtual void Startup();
};

#endif
