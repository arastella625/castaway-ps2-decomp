#ifndef GAME_UI_TARGETS_TSC5_UIINVENTORYITEM_H
#define GAME_UI_TARGETS_TSC5_UIINVENTORYITEM_H

#include "common/types.h"

class InventoryItem;

// Wii: UIInventoryItem, one item in the inventory screen. Only the functions decompiled so far
// are declared, as plain member functions; the fields are only the ones they touch.
class UIInventoryItem {
public:
    u32 pad_0x0;
    InventoryItem *mItem; // 0x04

    bool GetOwnerInfo(u16 *text);
};

#endif
