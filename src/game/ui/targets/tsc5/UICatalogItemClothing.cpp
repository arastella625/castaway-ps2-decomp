#include "game/ui/targets/tsc5/UICatalogItemClothing.h"
#include "game/simulator/core/Inventory.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

UISimulatorSupport::UICatalogItemClothing::~UICatalogItemClothing()
{
}

bool UISimulatorSupport::UICatalogItemClothing::IsEatFromInventory() const
{
    return false;
}

bool UISimulatorSupport::UICatalogItemClothing::IsPutInHand() const
{
    return false;
}

bool UISimulatorSupport::UICatalogItemClothing::IsCultivatable() const
{
    return false;
}

bool UISimulatorSupport::UICatalogItemClothing::IsClothing() const
{
    return true;
}

bool UISimulatorSupport::UICatalogItemClothing::IsPlaceable() const
{
    return false;
}

ClothingItem *UISimulatorSupport::UICatalogItemClothing::GetClothingItem()
{
    return mItem;
}

UISimulatorSupport::UICatalogItemClothing::UICatalogItemClothing() : mItem(0), mCatalogToken(0)
{
}

// Only a clothing item is kept; the small shader is its icon when it has a catalog token.
void UISimulatorSupport::UICatalogItemClothing::Initialize(InventoryItem *item)
{
    if (item && item->IsClothing()) {
        mItem = (ClothingItem *)item;
        mCatalogToken = (const ClothingCatalogToken *)mItem->GetCatalogToken();
        if (mCatalogToken)
            mSmallShader = mItem->GetSmallIconID();
    }
}

// The token's name, or the missing-name string when there is no token or the name is empty.
// The row lookup's result is unused, as on the Wii.
void UISimulatorSupport::UICatalogItemClothing::GetName(u16 *name) const
{
    if (mCatalogToken == 0) {
        mItem->GetClothingItemLookup();
        ewcscpy(name, gCatalogMissingName);
    } else if (mCatalogToken->mName.entry && ewcslen(mCatalogToken->mName.entry->characters)) {
        ewcscpy(name, mCatalogToken->mName);
    } else {
        mItem->GetClothingItemLookup();
        ewcscpy(name, gCatalogMissingName);
    }
}

void UISimulatorSupport::UICatalogItemClothing::GetDesc(u16 *desc) const
{
    if (mCatalogToken == 0) {
        mItem->GetClothingItemLookup();
        ewcscpy(desc, gCatalogMissingDescription);
    } else if (mCatalogToken->mDesc.entry && ewcslen(mCatalogToken->mDesc.entry->characters)) {
        ewcscpy(desc, mCatalogToken->mDesc);
    } else {
        mItem->GetClothingItemLookup();
        ewcscpy(desc, gCatalogMissingDescription);
    }
}

int UISimulatorSupport::UICatalogItemClothing::GetPrice() const
{
    return 0;
}

int UISimulatorSupport::UICatalogItemClothing::GetUnlockLevel() const
{
    return 0;
}

int UISimulatorSupport::UICatalogItemClothing::GetMotives(int *a, int *b) const
{
    return 0;
}

bool UISimulatorSupport::UICatalogItemClothing::CanAddToInventory(InventoryItems *a) const
{
    return true;
}

void UISimulatorSupport::UICatalogItemClothing::AddToInventory(InventoryItems *inventory) const
{
    inventory->AddItem(mItem);
}

void UISimulatorSupport::UICatalogItemClothing::AddToInventory(InventoryItems *inventory, int count) const
{
    inventory->AddItem(mItem);
}

// The item's icon, else the token's big shader, else 0.
int UISimulatorSupport::UICatalogItemClothing::GetBigShader(u32 *shader)
{
    if (GetClothingItem()) {
        *shader = GetClothingItem()->GetSmallIconID();
        return 1;
    }
    if (mCatalogToken) {
        *shader = mCatalogToken->mBigShader;
        return 1;
    }
    *shader = 0;
    return 0;
}

bool UISimulatorSupport::UICatalogItemClothing::IsRecentlyUnlocked() const
{
    return false;
}

void UISimulatorSupport::UICatalogItemClothing::SetRecentlyUnlockedStatus(bool a)
{
}
