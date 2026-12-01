#include "game/ui/targets/tsc5/UICatalogItemIngredient.h"
#include "game/simulator/core/Inventory.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

// Words of the ingredient row that IngredientToken declares as shorts or padding: the catalog
// reads them whole with lw, as the Wii does.
static inline int RowWord(const IngredientToken *token, int offset)
{
    return *(const int *)((const u8 *)token + offset);
}

UISimulatorSupport::UICatalogItemIngredient::~UICatalogItemIngredient()
{
}

const IngredientToken *UISimulatorSupport::UICatalogItemIngredient::GetIngredient()
{
    return mToken;
}

bool UISimulatorSupport::UICatalogItemIngredient::IsEatFromInventory() const
{
    return false;
}

bool UISimulatorSupport::UICatalogItemIngredient::IsPutInHand() const
{
    return false;
}

bool UISimulatorSupport::UICatalogItemIngredient::IsCultivatable() const
{
    return false;
}

bool UISimulatorSupport::UICatalogItemIngredient::IsClothing() const
{
    return false;
}

UISimulatorSupport::UICatalogItemIngredient::UICatalogItemIngredient() : mToken(0)
{
}

void UISimulatorSupport::UICatalogItemIngredient::Initialize(const IngredientToken *token)
{
    mToken = token;
    mSmallShader = token->GetSmallShaderSymbol();
}

void UISimulatorSupport::UICatalogItemIngredient::GetName(u16 *name) const
{
    ELocString string;
    if (mToken->GetName(string))
        ewcscpy(name, string);
}

void UISimulatorSupport::UICatalogItemIngredient::GetDesc(u16 *desc) const
{
    ELocString string;
    if (mToken->GetDescription(string))
        ewcscpy(desc, string);
}

int UISimulatorSupport::UICatalogItemIngredient::GetPrice() const
{
    return mToken->field_0x2;
}

int UISimulatorSupport::UICatalogItemIngredient::GetUnlockLevel() const
{
    return RowWord(mToken, 0x1c);
}

// Three motive deltas from the row, each with its motive kind: 0 from word 0xC; 5 from word
// 0x14 when word 0x34 is 8 or 16, else 3 from word 0x18; 4 from word 0x10.
int UISimulatorSupport::UICatalogItemIngredient::GetMotives(int *values, int *kinds) const
{
    values[0] = RowWord(mToken, 0xc);
    kinds[0] = 0;
    int type = RowWord(mToken, 0x34);
    if (type == 8 || type == 0x10) {
        values[1] = RowWord(mToken, 0x14);
        kinds[1] = 5;
    } else {
        values[1] = RowWord(mToken, 0x18);
        kinds[1] = 3;
    }
    values[2] = RowWord(mToken, 0x10);
    kinds[2] = 4;
    return 0;
}

bool UISimulatorSupport::UICatalogItemIngredient::CanAddToInventory(InventoryItems *a) const
{
    return true;
}

void UISimulatorSupport::UICatalogItemIngredient::AddToInventory(InventoryItems *inventory) const
{
    inventory->AddTokenItem(mToken->mID, 1);
}

void UISimulatorSupport::UICatalogItemIngredient::AddToInventory(InventoryItems *inventory, int count) const
{
    inventory->AddTokenItem(mToken->mID, count);
}

int UISimulatorSupport::UICatalogItemIngredient::GetBigShader(u32 *shader)
{
    *shader = mToken->GetLargeShaderSymbol();
    return 1;
}

bool UISimulatorSupport::UICatalogItemIngredient::IsRecentlyUnlocked() const
{
    return false;
}

void UISimulatorSupport::UICatalogItemIngredient::SetRecentlyUnlockedStatus(bool a)
{
}
