#include "game/ui/targets/tsc5/UICatalogItemInventoryToken.h"
#include "game/simulator/core/Inventory.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

UISimulatorSupport::UICatalogItemInventoryToken::~UICatalogItemInventoryToken()
{
}

const InventoryTokens *UISimulatorSupport::UICatalogItemInventoryToken::GetInventoryToken()
{
    return mToken;
}

bool UISimulatorSupport::UICatalogItemInventoryToken::IsClothing() const
{
    return false;
}

UISimulatorSupport::UICatalogItemInventoryToken::UICatalogItemInventoryToken() : mToken(0)
{
}

void UISimulatorSupport::UICatalogItemInventoryToken::Initialize(const InventoryTokens *token)
{
    mToken = token;
    mSmallShader = token->GetSmallShaderSymbol(true);
}

void UISimulatorSupport::UICatalogItemInventoryToken::GetName(u16 *name) const
{
    ELocString string;
    if (mToken->GetName(string))
        ewcscpy(name, string);
    else
        ewcscpy(name, gCatalogMissingName);
}

void UISimulatorSupport::UICatalogItemInventoryToken::GetDesc(u16 *desc) const
{
    ELocString string;
    if (mToken->GetDescription(string))
        ewcscpy(desc, string);
    else
        ewcscpy(desc, gCatalogMissingDescription);
}

int UISimulatorSupport::UICatalogItemInventoryToken::GetPrice() const
{
    return 0;
}

int UISimulatorSupport::UICatalogItemInventoryToken::GetUnlockLevel() const
{
    return 0;
}

// A food token shows its ingredient row's motives (the token's 0x0E is the ingredient ID):
// kinds 0, 3 and 4 from the row's words 0xC, 0x18 and 0x10. The ID is tested as a u16 (lhu)
// and passed as the s16 it is declared as (lh), so the row's 0x0E is likely unsigned.
int UISimulatorSupport::UICatalogItemInventoryToken::GetMotives(int *values, int *kinds) const
{
    if (mToken && *(const u16 *)&mToken->field_0xe) {
        const IngredientToken *ingredient = GetIngredientManager()->FindIngredientToken(mToken->field_0xe);
        if (ingredient) {
            const int *row = (const int *)ingredient;
            values[0] = row[0xc / 4];
            kinds[0] = 0;
            values[1] = row[0x18 / 4];
            kinds[1] = 3;
            values[2] = row[0x10 / 4];
            kinds[2] = 4;
        }
    }
    return 0;
}

bool UISimulatorSupport::UICatalogItemInventoryToken::CanAddToInventory(InventoryItems *a) const
{
    return true;
}

void UISimulatorSupport::UICatalogItemInventoryToken::AddToInventory(InventoryItems *inventory) const
{
    inventory->AddTokenItem(mToken->mID, 1);
}

void UISimulatorSupport::UICatalogItemInventoryToken::AddToInventory(InventoryItems *inventory, int count) const
{
    inventory->AddTokenItem(mToken->mID, count);
}

int UISimulatorSupport::UICatalogItemInventoryToken::GetBigShader(u32 *shader)
{
    if (mToken->GetLargeShaderSymbol(true)) {
        *shader = mToken->GetLargeShaderSymbol(true);
        return 1;
    }
    return 0;
}

// Flag 0x80 (fast food), 0x100 (hand object) and 0x400 (can be planted) of the token's row. As
// a conditional the game's lw, sra, andi survive; written as a shift and mask, bit 7 is narrowed
// to a byte load.
bool UISimulatorSupport::UICatalogItemInventoryToken::IsEatFromInventory() const
{
    return (mToken->mFlags & 0x80) ? 1 : 0;
}

bool UISimulatorSupport::UICatalogItemInventoryToken::IsPutInHand() const
{
    return (mToken->mFlags & 0x100) ? 1 : 0;
}

bool UISimulatorSupport::UICatalogItemInventoryToken::IsCultivatable() const
{
    return (mToken->mFlags & 0x400) ? 1 : 0;
}

bool UISimulatorSupport::UICatalogItemInventoryToken::IsRecentlyUnlocked() const
{
    return false;
}

void UISimulatorSupport::UICatalogItemInventoryToken::SetRecentlyUnlockedStatus(bool a)
{
}
