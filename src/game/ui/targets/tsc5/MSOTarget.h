#ifndef GAME_UI_TARGETS_TSC5_MSOTARGET_H
#define GAME_UI_TARGETS_TSC5_MSOTARGET_H

#include "common/types.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

// Wii: MSOItemManager, the list of catalog entries a shop shows. Only what the shops call.
class MSOItemManager {
public:
    void Initialize(UISimulatorSupport::SelectorFilterFunctor *filter); // 0x2C9EA8
};

// Wii: MSOTarget, the shop screen; the plaza stores derive from it. Its PS2 constructor and
// destructor (0x2CA190, 0x2CAD00) store two vtables, at 0x84 and 0x88, so it has a second base
// after UIObjectBase; neither is declared yet, and the functions are plain members. The
// fields are only the ones the decompiled code touches.
class MSOTarget {
public:
    u8 pad_0x0[0x164];          // 0x000  the vptrs are at 0x84 and 0x88
    MSOItemManager mItemManager; // 0x164

    // Wii: m_ShopLevel, the plaza's shop level; the catalog filter takes it.
    static s16 m_ShopLevel; // 0x499AB0

    void Update();
};

#endif
