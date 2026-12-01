#ifndef GAME_UI_TARGETS_TSC5_UICATALOGITEMINVENTORYTOKEN_H
#define GAME_UI_TARGETS_TSC5_UICATALOGITEMINVENTORYTOKEN_H

#pragma interface

#include "common/types.h"
#include "game/ui/targets/tsc5/UICatalogItemBase.h"

struct InventoryTokens;

namespace UISimulatorSupport {
// Wii: UICatalogItemInventoryToken, a catalog entry for an inventory token. PS2 vtable
// 0x4D3B68; slot 21 is its own.
class UICatalogItemInventoryToken : public UICatalogItemBase {
public:
    const InventoryTokens *mToken; // 0x08

    UICatalogItemInventoryToken();
    void Initialize(const InventoryTokens *token);

    virtual ~UICatalogItemInventoryToken();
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
    virtual const InventoryTokens *GetInventoryToken();
};
}

#endif
