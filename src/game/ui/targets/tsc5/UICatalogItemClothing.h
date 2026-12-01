#ifndef GAME_UI_TARGETS_TSC5_UICATALOGITEMCLOTHING_H
#define GAME_UI_TARGETS_TSC5_UICATALOGITEMCLOTHING_H

#pragma interface

#include "common/EGlobal.h"
#include "common/types.h"
#include "game/ui/targets/tsc5/UICatalogItemBase.h"

class InventoryItem;

namespace UISimulatorSupport {
// What ClothingItem::GetCatalogToken's word points to: the catalog strings and the big icon.
// The struct's name and its fields' are ours, from GetName, GetDesc and GetBigShader.
struct ClothingCatalogToken {
    u32 pad_0x0;          // 0x00
    ELocString mName;     // 0x04
    ELocString mDesc;     // 0x08
    u32 pad_0xc;          // 0x0c
    u32 mBigShader;       // 0x10
};

// Wii: UICatalogItemClothing, a catalog entry for a clothing item. PS2 vtable 0x4D3AA8;
// slot 21 is its own.
class UICatalogItemClothing : public UICatalogItemBase {
public:
    ClothingItem *mItem;                       // 0x08
    const ClothingCatalogToken *mCatalogToken; // 0x0c

    UICatalogItemClothing();
    void Initialize(InventoryItem *item);

    virtual ~UICatalogItemClothing();
    virtual void GetName(u16 *name) const;
    virtual void GetDesc(u16 *desc) const;
    virtual int GetPrice() const;
    virtual int GetUnlockLevel() const;
    virtual int GetMotives(int *values, int *kinds) const;
    virtual int GetBigShader(u32 *shader);
    virtual bool IsRecentlyUnlocked() const;
    virtual bool IsEatFromInventory() const;
    virtual bool IsPutInHand() const;
    virtual bool IsCultivatable() const;
    virtual bool IsClothing() const;
    virtual bool CanAddToInventory(InventoryItems *inventory) const;
    virtual void AddToInventory(InventoryItems *inventory) const;
    virtual void AddToInventory(InventoryItems *inventory, int count) const;
    virtual void SetRecentlyUnlockedStatus(bool a);
    virtual ClothingItem *GetClothingItem();
    virtual bool IsPlaceable() const;
};
}

#endif
