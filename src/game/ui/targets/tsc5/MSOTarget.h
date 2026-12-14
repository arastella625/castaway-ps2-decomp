#ifndef GAME_UI_TARGETS_TSC5_MSOTARGET_H
#define GAME_UI_TARGETS_TSC5_MSOTARGET_H

#pragma interface

#include "common/EGlobal.h"
#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/HelpDialogCallback.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

// Wii: MSOItemManager, the list of catalog entries a shop shows. Only what the shops call.
class MSOItemManager {
public:
    void Initialize(UISimulatorSupport::SelectorFilterFunctor *filter); // 0x2C9EA8
};

// Wii: MSOTarget, the shop screen; the plaza stores derive from it. UIObjectBase's vptr is at
// 0x84 and HelpDialogCallback's at 0x88: the shops' destructors store both. PS2 vtable 0x4D3858,
// constructor 0x2CA190, destructor 0x2CAD00. The fields are only the ones the decompiled code
// touches.
class MSOTarget : public UIObjectBase, public HelpDialogCallback {
public:
    u8 pad_0x8c[0xcc];           // 0x08c
    // The smoothie, ice cream and coffee shops set these to false and true; Wii bytes.
    bool field_0x158;            // 0x158 Wii +0x170
    bool field_0x15c;            // 0x15c Wii +0x171
    int field_0x160;             // 0x160 Wii +0x174; the emporium sets it to 3, a word on both
    MSOItemManager mItemManager; // 0x164

    // Wii: m_ShopLevel, the plaza's shop level; the catalog filter takes it.
    static s16 m_ShopLevel; // 0x499AB0

    MSOTarget();          // 0x2CA190
    virtual ~MSOTarget(); // 0x2CAD00
    virtual void SetVariable(const char *name, const char *value); // 0x2CAF40
    virtual int GetVariable(const char *name);                     // 0x2CB208
    virtual int GetLocalizable(const char *name);                  // 0x2CB590
    virtual void Update();
    virtual ELocString GetShopName();
    virtual void InitializeItemManager();
    virtual void onHelpDialogSelection(int selection);

    void UpdateSelectedItemInfo(); // 0x2CBB80
};

#endif
