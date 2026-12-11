#include "game/simulator/core/Plan.h"

#include "game/simulator/core/CatalogResourceImpl.h"
#include "game/simulator/core/Inventory.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/objectdata/XObjLang.h"

// Wii: GetNextRandomNumber, and SRand, which the PS2 build inlines.
u32 GetNextRandomNumber();

inline u32 SRand(u32 limit)
{
    if (limit == 0)
        return 0;
    return GetNextRandomNumber() % limit;
}

// The symbol of the "no picture" shader that the tokens fall back on too; our name.
const u32 kNoShader = 0x7515FCF3;

// What a clothing plan without its own strings shows. Wii: tempClothingName.
extern ELocEntry tempClothingName;        // 0x4923A0
extern ELocEntry tempClothingDescription; // 0x4923A4

// Takes the resources out of the tribe's inventory, unless one of them runs short or the
// cheat is on.
int Plan::ChargeTheSimForThePlan() const
{
    InventoryItems *inventory = InventoryItems::GetTribeInventoryOutOfLine();
    if (inventory == 0)
        return 0;
    if (PlanManager::GetInstanceInline()->IgnoringRequirements())
        return 1;
    for (int i = 0; i < mResourceCount.size(); i++) {
        if (inventory->GetTokenItemCount(GetResource(i)->mID) < mResourceCount[i])
            return 0;
    }
    for (int i = 0; i < mResourceCount.size(); i++)
        inventory->RemoveItem(inventory->GetTokenItemIndexOutOfLine(GetResource(i)->mID), mResourceCount[i]);
    return 1;
}

int Plan::GetName(ELocString &name) const
{
    if (mCatalog) {
        name.entry = mCatalog->mName;
        return 1;
    }
    if (mType == kObject || mType == kObjectAndToken) {
        ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(mGUID);
        if (selector == 0)
            return 0;
        name = selector->GetMasterSelectorInline()->GetSelectorCatalogResource()->GetName();
        return 1;
    }
    if (mType == kClothing)
        name.entry = &tempClothingName;
    return 0;
}

int Plan::GetDescription(ELocString &desc) const
{
    if (mCatalog) {
        desc.entry = mCatalog->mDesc;
        return 1;
    }
    if (mType == kObject || mType == kObjectAndToken) {
        ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(mGUID);
        if (selector == 0)
            return 0;
        desc = selector->GetMasterSelectorInline()->GetSelectorCatalogResource()->GetDescription();
        return 1;
    }
    if (mType == kClothing)
        desc.entry = &tempClothingDescription;
    return 0;
}

u32 Plan::GetLargeShaderSymbol() const
{
    if (mCatalog && mCatalog->mLargeShader)
        return mCatalog->mLargeShader;
    if (mType == kObjectAndToken) {
        if (InventoryItems::GetTribeInventoryOutOfLine()) {
            const InventoryTokens *token = InventoryItems::GetTokenFromIDOutOfLine(mTokenID);
            if (token && token->GetLargeShaderSymbol(false))
                return token->GetLargeShaderSymbol(false);
        }
        ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(mGUID);
        if (selector == 0)
            return kNoShader;
        if (selector->GetDefinition()) {
            const u32 *extra = *(const u32 **)&selector->GetDefinition()[0x60];
            if (extra && extra[7])
                return extra[7];
        }
        return kNoShader;
    }
    if (mType == kObject) {
        ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(mGUID);
        if (selector == 0)
            return kNoShader;
        if (selector->GetDefinition()) {
            const u32 *extra = *(const u32 **)&selector->GetDefinition()[0x60];
            if (extra && extra[7])
                return extra[7];
        }
        return kNoShader;
    }
    if (mType == kToken) {
        if (InventoryItems::GetTribeInventoryOutOfLine()) {
            const InventoryTokens *token = InventoryItems::GetTokenFromIDOutOfLine(mTokenID);
            if (token && token->GetLargeShaderSymbol(false))
                return token->GetLargeShaderSymbol(false);
        }
        return kNoShader;
    }
    return kNoShader;
}

u32 Plan::GetSmallShaderSymbol() const
{
    if (mCatalog && mCatalog->mSmallShader)
        return mCatalog->mSmallShader;
    if (mType == kObjectAndToken) {
        if (InventoryItems::GetTribeInventoryOutOfLine()) {
            const InventoryTokens *token = InventoryItems::GetTokenFromIDOutOfLine(mTokenID);
            if (token && token->GetSmallShaderSymbol(false))
                return token->GetSmallShaderSymbol(false);
        }
        ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(mGUID);
        if (selector == 0)
            return kNoShader;
        if (selector->GetDefinition()) {
            const u32 *extra = *(const u32 **)&selector->GetDefinition()[0x60];
            if (extra && extra[7])
                return extra[7];
        }
        return kNoShader;
    }
    if (mType == kObject) {
        ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(mGUID);
        if (selector == 0)
            return kNoShader;
        if (selector->GetDefinition()) {
            const u32 *extra = *(const u32 **)&selector->GetDefinition()[0x60];
            if (extra && extra[7])
                return extra[7];
        }
        return kNoShader;
    }
    if (mType == kToken) {
        if (InventoryItems::GetTribeInventoryOutOfLine()) {
            const InventoryTokens *token = InventoryItems::GetTokenFromIDOutOfLine(mTokenID);
            if (token && token->GetSmallShaderSymbol(false))
                return token->GetSmallShaderSymbol(false);
        }
        return kNoShader;
    }
    return kNoShader;
}

int Plan::DoesSimFillRequirement(int index, int objectKind) const
{
    if (index >= mRequirementKind.size())
        return 0;
    if (PlanManager::GetInstanceInline()->IgnoringRequirements())
        return 1;
    switch (mRequirementKind[index]) {
    case kRequireTool: {
        InventoryItems *inventory = InventoryItems::GetTribeInventoryOutOfLine();
        if (inventory == 0)
            return 0;
        s16 token = 0;
        return inventory->DoesSimHaveTool(mRequirementType[index], mRequirementLevel[index], token);
    }
    case kRequireSkill: {
        Neighbor *neighbor = _globals.mPlayerPerson->GetNeighbor();
        int skill = neighbor->GetNeighborPersonData(GetRequirementType(index)) / 100;
        return skill >= mRequirementLevel[index];
    }
    case kRequireObject:
        return IsMadeAtObject(objectKind);
    }
    return 0;
}

int Plan::PutItemInInventory() const
{
    if (mType == kToken || mType == kObjectAndToken)
        return mTokenID != 0x13;
    if (mType == kClothing)
        return 1;
    return !PutItemOnGroundInline();
}

int Plan::ClayOrSandRequired() const
{
    for (int i = 0; i < mResourceCount.size(); i++) {
        const InventoryTokens *resource = GetResource(i);
        if (resource->mID == 0x7c)
            return 1;
        if (resource->mID == 0x70)
            return 1;
    }
    return 0;
}

// Whether a notification unlocks the plan. It must be one of the plan's ways to unlock; then
// every skill minimum and tool the plan lists must be there, and the rest is chance, better
// with each skill point above a bonus's threshold.
int Plan::TryToUnlockPlan(s16 kind, int value, cXPerson *person) const
{
    int count = mUnlockKind.size();
    int i;
    for (i = 0; i < count; i++) {
        if (kind == mUnlockKind[i] && value == mUnlockValue[i])
            break;
    }
    if (i == mUnlockKind.size())
        return 0;
    int which = i;
    int chance = mUnlockChance[which];
    for (i = 0; i < count; i++) {
        if (i == which)
            continue;
        // BUG: this tests the matched way to unlock, not the one the loop is at.
        if (mUnlockKind[which] == kUnlockMinSkill) {
            if (person->GetNeighbor()->GetNeighborPersonData(value) / 100 < mUnlockAmount[i])
                return 0;
        } else if (mUnlockKind[i] == kUnlockNeedTool) {
            s16 token = 0;
            InventoryItems *inventory = InventoryItems::GetTribeInventoryOutOfLine();
            if (inventory == 0)
                return 0;
            if (!inventory->DoesSimHaveTool(value, mUnlockAmount[i], token))
                return 0;
        }
    }
    for (i = 0; i < count; i++) {
        if (i == which)
            continue;
        if (mUnlockKind[i] == kUnlockSkillBonus) {
            int above = person->GetNeighbor()->GetNeighborPersonData(value) / 100 - mUnlockAmount[i];
            if (above > 0)
                chance += mUnlockChance[i] * above;
        }
    }
    return (int)SRand(100) <= chance;
}

// The object numbers that pass: 26 the forge, 27 to 29 the workbenches from worst to best, 30
// to 33 four objects of their own (GetRequirementName has their GUIDs).
int Plan::IsMadeAtObject(int objectKind) const
{
    int type = 0;
    int level = 0;
    switch (objectKind) {
    case 26:
        type = 2;
        break;
    case 27:
        type = 1;
        break;
    case 28:
        type = 1;
        level = 1;
        break;
    case 29:
        type = 1;
        level = 2;
        break;
    case 30:
        type = 5;
        break;
    case 31:
        type = 6;
        break;
    case 32:
        type = 7;
        break;
    case 33:
        type = 8;
        break;
    }
    for (int i = 0; i < mRequirementKind.size(); i++) {
        if (mRequirementKind[i] == kRequireObject && type == mRequirementType[i]
            && mRequirementLevel[i] <= level)
            return 1;
    }
    return 0;
}
