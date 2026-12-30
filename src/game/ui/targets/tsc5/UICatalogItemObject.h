#ifndef GAME_UI_TARGETS_TSC5_UICATALOGITEMOBJECT_H
#define GAME_UI_TARGETS_TSC5_UICATALOGITEMOBJECT_H

#pragma interface

#include "common/types.h"
#include "game/ui/targets/tsc5/UICatalogItemBase.h"

namespace UISimulatorSupport {
// Wii: UICatalogItemObject, a catalog entry for a buyable object. PS2 vtable 0x4D3CE0.
class UICatalogItemObject : public UICatalogItemBase {
public:
    ObjSelector *mSelector; // 0x08

    UICatalogItemObject();     // 0x2E9E48
    void Initialize(int guid); // 0x2E9E68, Wii's name
    virtual ~UICatalogItemObject();
    virtual void GetName(u16 *name) const;
    virtual void GetDesc(u16 *desc) const;
    virtual int GetPrice() const;
    virtual int GetUnlockLevel() const;
    virtual int GetMotives(int *values, int *kinds) const;
    virtual int Get3DShader(ObjectDefinition *a);
    virtual ObjSelector *GetSelector();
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
