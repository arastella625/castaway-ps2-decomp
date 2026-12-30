#ifndef GAME_UI_TARGETS_TSC5_MSOTARGET_H
#define GAME_UI_TARGETS_TSC5_MSOTARGET_H

#pragma interface

#include "common/EGlobal.h"
#include "common/types.h"
#include "game/ui/core/HelpDialog.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/HelpDialogCallback.h"
#include "game/ui/targets/tsc5/UICatalogItemBase.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

// Wii: MSOItemManager, the list of catalog entries a shop shows. Only what the shops call.
class MSOItemManager {
public:
    UISimulatorSupport::UICatalogItemBase **mItems; // 0x0
    u32 mCount;                                     // 0x4

    // Wii: the filter's category, and not above its shop level.
    bool TokenItemAllowable(const UISimulatorSupport::SelectorFilterFunctor *filter,
                            const IngredientToken *token); // 0x2E2C80
    int GetNumItems() const { return mCount; }
    UISimulatorSupport::UICatalogItemBase *GetItem(u32 i)
    {
        if (mItems == 0)
            return 0;
        if (i < mCount)
            return mItems[i];
        return 0;
    }
    void Initialize(UISimulatorSupport::SelectorFilterFunctor *filter); // 0x2C9EA8
};

// Wii: MSOTarget, the shop screen; the plaza stores derive from it. UIObjectBase's vptr is at
// 0x84 and HelpDialogCallback's at 0x88: the shops' destructors store both. PS2 vtable 0x4D3858,
// constructor 0x2CA190, destructor 0x2CAD00. The fields are only the ones the decompiled code
// touches.
class MSOTarget : public UIObjectBase, public HelpDialogCallback {
public:
    u8 pad_0x8c[0x14];           // 0x08c
    HelpDialog mHelp;            // 0x0a0 Wii +0xbc, the inventory-full message. Name ours.
    u32 pad_0x140;
    int mCurrentItem;            // 0x144
    u32 pad_0x148;
    bool mPurchased;             // 0x14c Wii +0x16d. Name ours.
    u32 pad_0x150;
    bool mClosing;               // 0x154 Wii +0x16f: end_dialog acts once. Name ours.
    // The smoothie, ice cream and coffee shops set these to false and true; Wii bytes.
    bool field_0x158;            // 0x158 Wii +0x170
    bool field_0x15c;            // 0x15c Wii +0x171
    int field_0x160;             // 0x160 Wii +0x174; the emporium sets it to 3, a word on both
    MSOItemManager mItemManager; // 0x164
    u8 pad_0x16c[0x20];
    UISimulatorSupport::UICatalogItemBase *mBought; // 0x18c Wii +0x1a0, what end_dialog returns
                                                    //       to the tree. Name ours.

    // Wii: m_ShopLevel, the plaza's shop level; the catalog filter takes it.
    static int m_ShopLevel; // 0x499AB0
    static u32 m_ReturnGUID;    // 0x499AA4  the bought object's GUID. Name ours.
    static int m_ReturnPoints;  // 0x499AA8, Wii's name
    static s16 m_ReturnTokenID; // 0x499AAC  Wii's name: the bought ingredient's ID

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
    // Wii's names.
    bool end_dialog(bool accepted); // 0x2CBA40
    bool PurchaseSelectedItem();    // 0x2CB870
    char *GetNewlyAvailableList();  // 0x2CBDE8, the new items' numbers with commas
    UISimulatorSupport::UICatalogItemBase *get_current_item(); // 0x2E2F18, Wii's name
};

#endif
