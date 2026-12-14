#include "game/simulator/core/Plan.h"

#include "game/simulator/core/Inventory.h"
#include "game/simulator/core/InventoryItems.h"

// Wii core2: the small Plan getters. The class's file is core/Plan.cpp; these are here because
// the Wii build keeps them in core2. Each function with a jump table has a file of its own
// (PlanCatalogMotive.cpp, PlanSkillToImprove.cpp, PlanConstructionMotion.cpp).

int Plan::GetResourceCount(int index) const
{
    if (index < mResourceCount.size())
        return mResourceCount[index];
    return 0;
}

int Plan::GetRequirementLevel(int index) const
{
    if (index < mRequirementLevel.size())
        return mRequirementLevel[index];
    return 0;
}

int Plan::GetCatalogValue(int index) const
{
    if (index < mCatalogValue.size())
        return mCatalogValue[index];
    return 0;
}

// A token plan whose token goes to the Sim's hand: the fishing spear (0x13), or a fast tool.
int Plan::PutItemInHand() const
{
    if (mType == kObjectAndToken) {
        if (mTokenID == 0x13)
            return 1;
        if (InventoryItems::GetTribeInventoryOutOfLine() == 0)
            return 0;
        const InventoryTokens *token = InventoryItems::GetTokenFromIDOutOfLine(mTokenID);
        if (token && (token->mFlags & 0x20))
            return 1;
    }
    return 0;
}

int Plan::PutItemOnGround() const
{
    return PutItemOnGroundInline();
}

int Plan::AddTokenToInventory() const
{
    if (mType == kToken || mType == kObjectAndToken)
        return mTokenID != 0x13;
    return 0;
}

// Wii reads the half-word at 0x0A.
s16 Plan::GetResourcePile() const
{
    return pad_0xa;
}
