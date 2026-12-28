#include "game/ui/targets/tsc5/UIInventoryItem.h"
#include "common/EGlobal.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core/Inventory.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/ui/targets/tsc5/UICatalogItemClothing.h"
#include "game/ui/targets/tsc5/UICatalogItemInventoryToken.h"
#include "game/ui/targets/tsc5/UICatalogItemObject.h"

void UIInventoryItem::Initialize(InventoryItem *item, int index)
{
    if (item) {
        if (item->IsClothing()) {
            UISimulatorSupport::UICatalogItemClothing *clothing =
                new UISimulatorSupport::UICatalogItemClothing;
            clothing->Initialize(item);
            mCatalogItem = clothing;
        } else if (item->GetToken()) {
            UISimulatorSupport::UICatalogItemInventoryToken *token =
                new UISimulatorSupport::UICatalogItemInventoryToken;
            token->Initialize(item->GetToken());
            mCatalogItem = token;
        } else if (item->GetGuid()) {
            UISimulatorSupport::UICatalogItemObject *object =
                new UISimulatorSupport::UICatalogItemObject;
            object->Initialize(item->GetGuid());
            mCatalogItem = object;
        }
        mIndex = index;
        mItem = item;
    }
}

// "Owned by" and the owner's full name, for an item with an owner; false for one without.
bool UIInventoryItem::GetOwnerInfo(u16 *text)
{
    if (mItem->GetOwnerID() <= 0)
        return false;
    if (text) {
        ELocString label = _globals.GetPDAString("info_owned_by");
        ewcscpy(text, label);
        Neighbor *owner = GetNeighborhood()->FindNeighborByID(mItem->GetOwnerID());
        if (owner) {
            BString2 name;
            owner->mSelector->GetUserFullName(name);
            ewcscat(text, name.c_str());
        }
    }
    return true;
}

// Wii: the four "inventory_status_" string names, by InventoryItem::GetStatusText. Name ours.
extern const char *gInventoryStatusNames[4]; // 0x492580

bool UIInventoryItem::GetStatusInfo(u16 *text)
{
    if (mItem->GetStatusText() < 0)
        return false;
    if (text) {
        const char *name = gInventoryStatusNames[mItem->GetStatusText()];
        ELocString status = _globals.GetNewUIString(name, 0);
        ewcscpy(text, status);
    }
    return true;
}

// An ingredient row's word at 4 is its "IngredientType" row, whose first short is the type.
static inline const s16 *GetIngredientTypeRow(const IngredientToken *ingredient)
{
    return (const s16 *)ingredient->pad_0x4;
}

bool UIInventoryItem::IsItemFruit(InventoryItem *item)
{
    bool result = false;
    IngredientManager *manager = GetIngredientManager();
    if (manager && item->GetCategory() == 2) {
        const InventoryTokens *token = item->GetToken();
        if (token) {
            u16 id = token->field_0xe;
            if (id) {
                const IngredientToken *ingredient = manager->FindIngredientToken(id);
                if (ingredient) {
                    const s16 *type = GetIngredientTypeRow(ingredient);
                    if (type && (*type == 1 || *type == 2))
                        result = true;
                }
            }
        }
    }
    return result;
}

bool UIInventoryItem::IsItemVeggieNutsGrains(InventoryItem *item)
{
    bool result = false;
    IngredientManager *manager = GetIngredientManager();
    if (manager && item->GetCategory() == 2) {
        const InventoryTokens *token = item->GetToken();
        if (token) {
            u16 id = token->field_0xe;
            if (id) {
                const IngredientToken *ingredient = manager->FindIngredientToken(id);
                if (ingredient) {
                    const s16 *type = GetIngredientTypeRow(ingredient);
                    if (type && (*type == 9 || *type == 3))
                        result = true;
                }
            }
        }
    }
    return result;
}

bool UIInventoryItem::IsItemSmallFish(InventoryItem *item)
{
    bool result = false;
    IngredientManager *manager = GetIngredientManager();
    if (manager && item->GetCategory() == 2) {
        const InventoryTokens *token = item->GetToken();
        if (token) {
            u16 id = token->field_0xe;
            if (id) {
                const IngredientToken *ingredient = manager->FindIngredientToken(id);
                if (ingredient) {
                    const s16 *type = GetIngredientTypeRow(ingredient);
                    if (type && (*type == 7))
                        result = true;
                }
            }
        }
    }
    return result;
}

bool UIInventoryItem::IsItemMediumFish(InventoryItem *item)
{
    bool result = false;
    IngredientManager *manager = GetIngredientManager();
    if (manager && item->GetCategory() == 2) {
        const InventoryTokens *token = item->GetToken();
        if (token) {
            u16 id = token->field_0xe;
            if (id) {
                const IngredientToken *ingredient = manager->FindIngredientToken(id);
                if (ingredient) {
                    const s16 *type = GetIngredientTypeRow(ingredient);
                    if (type && (*type == 6))
                        result = true;
                }
            }
        }
    }
    return result;
}

bool UIInventoryItem::IsItemLargeFish(InventoryItem *item)
{
    bool result = false;
    IngredientManager *manager = GetIngredientManager();
    if (manager && item->GetCategory() == 2) {
        const InventoryTokens *token = item->GetToken();
        if (token) {
            u16 id = token->field_0xe;
            if (id) {
                const IngredientToken *ingredient = manager->FindIngredientToken(id);
                if (ingredient) {
                    const s16 *type = GetIngredientTypeRow(ingredient);
                    if (type && (*type == 5))
                        result = true;
                }
            }
        }
    }
    return result;
}

bool UIInventoryItem::IsItemMeat(InventoryItem *item)
{
    bool result = false;
    IngredientManager *manager = GetIngredientManager();
    if (manager && item->GetCategory() == 2) {
        const InventoryTokens *token = item->GetToken();
        if (token) {
            u16 id = token->field_0xe;
            if (id) {
                const IngredientToken *ingredient = manager->FindIngredientToken(id);
                if (ingredient) {
                    const s16 *type = GetIngredientTypeRow(ingredient);
                    if (type && (*type == 4))
                        result = true;
                }
            }
        }
    }
    return result;
}

bool UIInventoryItem::IsItemSpice(InventoryItem *item)
{
    bool result = false;
    IngredientManager *manager = GetIngredientManager();
    if (manager && item->GetCategory() == 2) {
        const InventoryTokens *token = item->GetToken();
        if (token) {
            u16 id = token->field_0xe;
            if (id) {
                const IngredientToken *ingredient = manager->FindIngredientToken(id);
                if (ingredient) {
                    const s16 *type = GetIngredientTypeRow(ingredient);
                    if (type && (*type == 8))
                        result = true;
                }
            }
        }
    }
    return result;
}

void UIInventoryTab::ClearArray()
{
    delete[] mItems;
    mItems = 0;
}

void UIInventoryManager::RebuildAll()
{
    for (int i = 0; i < 12; i++)
        mTabs[i].Rebuild();
}

// Counts the items the filter passes, then makes the array.
void UIInventoryTab::Rebuild()
{
    ClearArray();
    if (mInventory) {
        int total = mInventory->mItems.size();
        mCount = 0;
        for (int i = 0; i < total; i++) {
            if (mFilter(mInventory->GetItem(i)))
                mCount++;
        }
        if (mCount) {
            mItems = new UIInventoryItem[mCount];
            int next = 0;
            for (int i = 0; i < total; i++) {
                if (mFilter(mInventory->GetItem(i))) {
                    mItems[next].Initialize(mInventory->GetItem(i), i);
                    next++;
                }
            }
        }
    }
}
