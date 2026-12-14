#ifndef GAME_UI_TARGETS_TSC5_UICATALOGITEMINGREDIENT_H
#define GAME_UI_TARGETS_TSC5_UICATALOGITEMINGREDIENT_H

#pragma interface

#include "common/types.h"
#include "game/ui/targets/tsc5/UICatalogItemBase.h"

namespace UISimulatorSupport {
// Wii: UICatalogItemIngredient, a catalog entry for an ingredient row. PS2 vtable 0x4D3C28.
class UICatalogItemIngredient : public UICatalogItemBase {
public:
    const IngredientToken *mToken; // 0x08

    UICatalogItemIngredient();
    void Initialize(const IngredientToken *token);

    virtual ~UICatalogItemIngredient();
    virtual void GetName(u16 *name) const;
    virtual void GetDesc(u16 *desc) const;
    virtual int GetPrice() const;
    virtual int GetUnlockLevel() const;
    virtual int GetMotives(int *values, int *kinds) const;
    virtual int GetBigShader(u32 *shader);
    virtual const IngredientToken *GetIngredient();
    virtual bool IsRecentlyUnlocked() const;
    virtual bool IsEatFromInventory() const;
    virtual bool IsPutInHand() const;
    virtual bool IsCultivatable() const;
    virtual bool IsClothing() const;
    virtual bool CanAddToInventory(InventoryItems *inventory) const;
    virtual void AddToInventory(InventoryItems *inventory) const;
    virtual void AddToInventory(InventoryItems *inventory, int count) const;
    virtual void SetRecentlyUnlockedStatus(bool a);
};
}

#endif
