#ifndef GAME_UI_TARGETS_TSC5_UICATALOGITEMBASE_H
#define GAME_UI_TARGETS_TSC5_UICATALOGITEMBASE_H

#pragma interface

#include "common/types.h"

class ClothingItem;
class InventoryItems;
class ObjSelector;
class ObjectDefinition;
struct IngredientToken;

namespace UISimulatorSupport {
// Wii: UICatalogItemBase, one entry of a shop's catalog. The Wii constructor zeroes the small
// shader and stores the vtable; with no base class the PS2 vptr follows the one field. The
// slots are the PS2 vtable's (0x4D4378, its out-of-line destructor 0x2EB318), checked by
// tools/verify_vtables.py; the six empty ones point at __pure_virtual.
class UICatalogItemBase {
public:
    u32 mSmallShader; // 0x00  Wii: GetSmallShader
    // vptr              0x04

    // Wii keeps it as a function (0x801D1B5C); the PS2 subclass constructors inline it.
    UICatalogItemBase() : mSmallShader(0) {}
    // Inline:each subclass destructor ends with this vtable store and nothing else.
    virtual ~UICatalogItemBase();
    virtual void GetName(u16 *name) const = 0;
    virtual void GetDesc(u16 *desc) const = 0;
    virtual int GetPrice() const = 0;
    virtual int GetUnlockLevel() const = 0;
    virtual int GetMotives(int *values, int *kinds) const = 0;
    virtual int Get3DShader(ObjectDefinition *a);
    virtual int GetBigShader(u32 *shader);
    virtual ObjSelector *GetSelector();
    virtual const IngredientToken *GetIngredient();
    virtual bool IsRecentlyUnlocked() const = 0;
    virtual bool IsEatFromInventory() const = 0;
    virtual bool IsPutInHand() const = 0;
    virtual bool IsCultivatable() const = 0;
    virtual bool IsClothing() const = 0;
    virtual bool IsCarriable();
    virtual bool CanAddToInventory(InventoryItems *inventory) const = 0;
    virtual void AddToInventory(InventoryItems *inventory) const = 0;
    virtual void AddToInventory(InventoryItems *inventory, int count) const = 0;
    virtual void SetRecentlyUnlockedStatus(bool a) = 0;
    virtual ClothingItem *GetClothingItem();

    u32 GetSmallShader() const { return mSmallShader; }
};

#ifndef UI_DEFINES_INLINE_COPIES // UIInlineCopies.cpp has the out-of-line copy
inline UICatalogItemBase::~UICatalogItemBase() {}
#endif
}

#endif
