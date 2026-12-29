#ifndef GAME_UI_TARGETS_TSC5_UIINVENTORYITEM_H
#define GAME_UI_TARGETS_TSC5_UIINVENTORYITEM_H

#include "common/types.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/ui/targets/tsc5/UICatalogItemBase.h"

class InventoryItems;

// Wii: UIInventoryItem, one item in the inventory screen, 12 bytes. The name list's
// constructor (0x2E3EB0) is a run of padding, not a function: UIInventoryTab::Rebuild inlines it.
class UIInventoryItem {
public:
    int mIndex;           // 0x00  the item's place in the family's InventoryItems, or -1. Name ours.
    InventoryItem *mItem; // 0x04  Wii: GetInventoryItem
    UISimulatorSupport::UICatalogItemBase *mCatalogItem; // 0x08  Wii: GetItem

    UIInventoryItem() : mIndex(-1), mItem(0), mCatalogItem(0) {}
    ~UIInventoryItem()
    {
        delete mCatalogItem;
        mCatalogItem = 0;
    }

    void Initialize(InventoryItem *item, int index); // 0x2CC928
    bool GetOwnerInfo(u16 *text);
    bool GetStatusInfo(u16 *text); // 0x2E3FD0

    // Wii: GetCount, inlined on PS2 (NV5Target::GetCountList). -1 for all but tokens.
    int GetCountInline()
    {
        if (mItem && mItem->GetCategory() == 2)
            return mItem->GetCount();
        return -1;
    }
    // Wii's name: how many of the screen's two information lines the item fills. Inlined.
    int GetNumInfoLines()
    {
        int lines = 0;
        if (GetStatusInfo(0))
            lines++;
        if (GetOwnerInfo(0))
            lines++;
        return lines;
    }
    InventoryItem *GetInventoryItem() { return mItem; }
    // Wii's name. The int return makes NV5Target::end_dialog read the whole word.
    int GetSimulatorIndex() { return mIndex; }
    UISimulatorSupport::UICatalogItemBase *GetItem() { return mCatalogItem; }

    // Wii's names. The inventory tabs' filters, which UIInventoryManager's constructor gives
    // its twelve tabs. Each food test reads the token's ingredient and that ingredient's type.
    static bool IsItemObject(InventoryItem *item);   // 0x2CCC40
    static bool IsItemFastTool(InventoryItem *item); // 0x2E40E8
    static bool IsItemAnyTool(InventoryItem *item);  // 0x2E4128
    static bool IsItemResource(InventoryItem *item); // 0x2CCB28
    static bool IsItemClothing(InventoryItem *item); // 0x2E41A8
    static bool IsItemFastFood(InventoryItem *item); // 0x2E4078
    static bool IsItemAnyFood(InventoryItem *item);  // 0x2CCA60
    // Wii keeps these three as functions; PS2 inlines them.
    static inline bool IsItemFoodIngredient(InventoryItem *item);
    static inline bool IsItemTool(InventoryItem *item);
    static inline bool IsItemFastToolInline(InventoryItem *item);
    static bool IsItemFruit(InventoryItem *item);            // 0x2E41E8  types 1 and 2
    static bool IsItemVeggieNutsGrains(InventoryItem *item); // 0x2E42A8  types 3 and 9
    static bool IsItemSmallFish(InventoryItem *item);        // 0x2E4378  type 7
    static bool IsItemMediumFish(InventoryItem *item);       // 0x2E4438  type 6
    static bool IsItemLargeFish(InventoryItem *item);        // 0x2E44F8  type 5
    static bool IsItemMeat(InventoryItem *item);             // 0x2E45B8  type 4
    static bool IsItemSpice(InventoryItem *item);            // 0x2E4678  type 8
};

// Wii: UIInventoryTab, the items of one inventory tab: those its filter passes.
class UIInventoryTab {
public:
    InventoryItems *mInventory; // 0x00
    UIInventoryItem *mItems;    // 0x04  an array of mCount, or null
    u32 mCount;                 // 0x08
    bool (*mFilter)(InventoryItem *item); // 0x0c

    UIInventoryTab() : mInventory(0), mItems(0), mCount(0) {}
    ~UIInventoryTab() { ClearArray(); }
    // Wii: Initialize, inlined on PS2 (UIInventoryManager's constructor).
    void Initialize(InventoryItems *inventory, bool (*filter)(InventoryItem *item))
    {
        if (inventory) {
            mInventory = inventory;
            mFilter = filter;
            Rebuild();
        }
    }
    void Rebuild();    // 0x2CCD48
    void ClearArray(); // 0x2E4748
    u32 GetCount() { return mCount; }
    // Null past the end. Name ours; inlined on PS2.
    UIInventoryItem *GetItem(u32 index)
    {
        if (index < mCount && mItems)
            return &mItems[index];
        return 0;
    }
};

// Wii: UIInventoryManager, the family's inventory split over the twelve tabs.
class UIInventoryManager {
public:
    InventoryItems *mInventory; // 0x00
    UIInventoryTab mTabs[12];   // 0x04

    UIInventoryManager(int mode); // 0x2CCEF8
    void RebuildAll();            // 0x2E47F0
    u32 GetCount(int tab) { return mTabs[tab].GetCount(); }
    UIInventoryItem *GetItem(int tab, u32 index) { return mTabs[tab].GetItem(index); }
    inline void RemoveItem(int tab, u32 index); // one of the item. NV5Target.cpp. Name ours.
    // The same body, which NV5Target::ExitBBHMode inlines.
    void RebuildAllInline()
    {
        for (int i = 0; i < 12; i++)
            mTabs[i].Rebuild();
    }
};

#endif
