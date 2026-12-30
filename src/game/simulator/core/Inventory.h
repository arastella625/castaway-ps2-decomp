#ifndef GAME_SIMULATOR_CORE_INVENTORY_H
#define GAME_SIMULATOR_CORE_INVENTORY_H

#include "common/EGlobal.h"
#include "common/ERQuickdata.h"
#include "common/eastl.h"
#include "common/types.h"
#include "game/simulator/core/ClothingItem.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/OwnableItem.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/objectdata/XObjLang.h"

// Wii: ERQuickdata::GetTable<T>, which fills in a pointer to the typed table.
inline void GetTableOf(ERQuickdata *data, const char *name, const ERQTable **result)
{
    const ERQTable *table = data->GetTable(name);
    if (table)
        *result = table;
    else
        *result = 0;
}

// What the word at 0x08 of an Ingredient row and of an InventoryTokens row points to: the
// row's strings and shader symbols. The struct's name and its fields' are ours, from the two
// classes' GetName, GetDescription and shader getters, which read the same offsets.
struct IngredientShaders {
    u32 pad_0x0;              // 0x00
    const ELocEntry *mName;   // 0x04  GetName's string
    const ELocEntry *mDesc;   // 0x08  GetDescription's string
    u32 mSmallShader;         // 0x0c
    u32 mLargeShader;         // 0x10
};

// One row of the "Ingredient" quickdata table, 0x44 bytes. The fields are scope 0x2a's columns.
struct IngredientToken {
    s16 mID;        // 0x00
    s16 field_0x2;  // 0x02
    u32 pad_0x4;    // 0x04
    const IngredientShaders *mShaders; // 0x08
    s16 field_0xc;  // 0x0c
    s16 pad_0xe;    // 0x0e
    s16 field_0x10; // 0x10
    s16 pad_0x12;   // 0x12
    s16 field_0x14; // 0x14
    s16 pad_0x16;   // 0x16
    s16 field_0x18; // 0x18
    s16 pad_0x1a;   // 0x1a
    s16 field_0x1c; // 0x1c
    s16 pad_0x1e;   // 0x1e
    u32 pad_0x20[6]; // 0x20
    s16 field_0x38; // 0x38
    s16 pad_0x3a;   // 0x3a
    u32 pad_0x3c[2]; // 0x3c

    // Each falls back on the other size, then on the symbol 0x7515FCF3.
    u32 GetLargeShaderSymbol() const; // 0x24F968
    u32 GetSmallShaderSymbol() const; // 0x24F9A0
    // Wii's names. The row's strings; 0 when it has none.
    int GetName(class ELocString &name) const;        // 0x24F928
    int GetDescription(class ELocString &desc) const; // 0x24F948
};
STATIC_ASSERT(IngredientToken_size, sizeof(IngredientToken) == 0x44);

// One row of the "IngredientType" quickdata table, 0x14 bytes (GetIngredientTypes' stride).
struct IngredientType {
    u8 pad_0x0[0x14];
};

// One row of the "FoodResult" quickdata table, 0x48 bytes: a dish and what makes it.
struct FoodResult {
    s16 mID;       // 0x00
    u16 pad_0x2;
    const IngredientToken *mIngredients[4]; // 0x04  null for none
    u8 pad_0x14[0x34];
};
STATIC_ASSERT(FoodResult_size, sizeof(FoodResult) == 0x48);

// Wii: IngredientManager. It's made the first time it's asked for.
class IngredientManager {
public:
    u32 mIngredientCount; // 0x00  the "Ingredient" table's row count (constructor)
    u32 mFoodResultCount; // 0x04  the "FoodResult" table's

    IngredientManager(); // 0x1FC380

    // Fill `out` with up to `max` row pointers; 0 for a null or empty `out`.
    bool GetIngredientTypes(const IngredientType **out, u32 max) const;   // 0x24F6D8
    // The same for "Ingredient"; true when every row fit.
    bool GetIngredientTokens(const IngredientToken **out, u32 max) const; // 0x24F7A0

    // The dish these make, in any order; a repeated ingredient counts once. Null for none.
    const FoodResult *FindFoodResult(s16 a, s16 b, s16 c, s16 d) const; // 0x1FC400

    // 0x24F898; the body under the second name is what InterpValue inlines.
    const IngredientToken *FindIngredientToken(s16 id) const;
    const IngredientToken *FindIngredientTokenInline(s16 id) const
    {
        const ERQTable *rows;
        GetTableOf(GetObjectFolder()->mDatabase, "Ingredient", &rows);
        for (u32 i = 0; i < rows->count; i++) {
            const IngredientToken *token = &((const IngredientToken *)rows->rows)[i];
            if (token->mID == id)
                return token;
        }
        return 0;
    }
};

extern IngredientManager *spIngredientManager;

IngredientManager *GetIngredientManager(); // 0x24F688

inline IngredientManager *GetIngredientManagerInline()
{
    if (spIngredientManager == 0)
        spIngredientManager = new IngredientManager;
    return spIngredientManager;
}

// One row of the "InventoryTokens" quickdata table, 0x24 bytes. The fields are scope 0x42's
// columns.
struct InventoryTokens {
    u32 mGuid;      // 0x00  the object GUID the token stands for, 0 for none
    u32 mFlags;     // 0x04  bit masks: 1 tool, 2 resource, 4 food, 0x20 fast tool, 0x80 fast food,
                    //       0x100 hand object, 0x400 can be planted, 0x4000 dye (TokenItem's tests)
    const IngredientShaders *mShaders; // 0x08  strings and shaders, as an Ingredient row's
    u16 mID;        // 0x0c
    s16 field_0xe;  // 0x0e
    s16 field_0x10; // 0x10
    s16 pad_0x12;   // 0x12
    s16 field_0x14; // 0x14
    s16 pad_0x16;   // 0x16
    s16 field_0x18; // 0x18
    s16 field_0x1a; // 0x1a
    s16 field_0x1c; // 0x1c
    s16 field_0x1e; // 0x1e
    s16 field_0x20; // 0x20
    s16 field_0x22; // 0x22

    int GetHarvestTool() const;
    // Wii's names. The row's strings, 0 when it has none, and its shader symbols.
    int GetName(class ELocString &name) const;        // 0x24F5A8
    int GetDescription(class ELocString &desc) const; // 0x24F618
    u32 GetLargeShaderSymbol(bool a) const;           // 0x1FC0C0
    u32 GetSmallShaderSymbol(bool a) const;           // 0x1FC1A0
    // TokenItem's tests go through this: written as (mFlags & mask) != 0 in each, the compiler
    // turns a single-bit test into a shift, and the game has andi then sltu.
    bool HasFlag(u32 mask) const { return (mFlags & mask) != 0; }
};
STATIC_ASSERT(InventoryTokens_size, sizeof(InventoryTokens) == 0x24);

inline const InventoryTokens *InventoryItems::GetTokenFromID(s16 id)
{
    if (id == 0)
        return 0;
    const ERQTable *table = GetObjectFolder()->mDatabase->GetTable("InventoryTokens");
    if (table == 0)
        return 0;
    for (u32 i = 0; i < table->count; i++) {
        const InventoryTokens *token = &((const InventoryTokens *)table->rows)[i];
        if (token->mID == id)
            return token;
    }
    return 0;
}

// The row of the "ClothingItems" table with this ID, or null. Inlined on PS2; the name is ours.
inline const ClothingItemsRow *InventoryItems::GetClothingItemsRow(s16 id)
{
    if (id == 0)
        return 0;
    const ERQTable *table = GetObjectFolder()->mDatabase->GetTable("ClothingItems");
    if (table == 0)
        return 0;
    for (u32 i = 0; i < table->count; i++) {
        if (((const ClothingItemsRow *)table->rows)[i].mID == id)
            return &((const ClothingItemsRow *)table->rows)[i];
    }
    return 0;
}

// Wii: GetTokenIDFromGUID. The token whose row's first word is the GUID, or 0.
inline s16 InventoryItems::GetTokenIDFromGUID(int guid)
{
    if (guid == 0)
        return 0;
    const ERQTable *table = GetObjectFolder()->mDatabase->GetTable("InventoryTokens");
    if (table == 0)
        return 0;
    for (u32 i = 0; i < table->count; i++) {
        const InventoryTokens *token = &((const InventoryTokens *)table->rows)[i];
        if (token->mGuid == (u32)guid)
            return token->mID;
    }
    return 0;
}

inline InventoryItems *InventoryItems::GetTribeInventory()
{
    cXPerson *person = _globals.mPlayerPerson;
    if (person == 0)
        return 0;
    return person->mNeighbor->GetFamily()->GetInventory();
}

inline int InventoryItems::GetTokenItemIndex(s16 id)
{
    int index = 0;
    for (InventoryItem **i = mItems.begin(); i != mItems.end(); ++i, ++index) {
        InventoryItem *item = *i;
        if (item->GetCategory() == 2 && item->GetID() == id)
            return index;
    }
    return -1;
}

inline bool InventoryItems::HasTokenEverBeenCollected(s16 id) const
{
    int word = id / 32;
    s16 bit = id % 32;
    bool collected = false;
    if (word <= mCollectedWords && mCollectedBits)
        collected = (mCollectedBits[word] >> bit) & 1;
    return collected;
}

// Wii: CountItems, GetNonTokenCount and GetItem. A place past the end is null.
inline int InventoryItems::CountItems()
{
    return mItems.size();
}

inline u8 InventoryItems::GetNonTokenCount() const
{
    return mNonTokenCount;
}

inline InventoryItem *InventoryItems::GetItem(int index)
{
    if (index >= (int)mItems.size())
        return 0;
    return mItems[index];
}

// Wii: GetObjectItemIndex, GetOwnableItemIndex and GetClothingItemIndex. The place of the first
// object with this GUID; of the ownable with this GUID whose ownership points for the owner are
// the highest above 0; of the first clothing item with this ID. -1 when there is none.
inline int InventoryItems::GetObjectItemIndex(int guid)
{
    int index = 0;
    for (InventoryItem **i = mItems.begin(); i != mItems.end(); ++i, ++index) {
        InventoryItem *item = *i;
        if (item->GetGuid() == guid)
            return index;
    }
    return -1;
}

inline int InventoryItems::GetOwnableItemIndex(s16 owner, int guid)
{
    int best = 0;
    int index = 0;
    int result = -1;
    for (InventoryItem **i = mItems.begin(); i != mItems.end(); ++i, ++index) {
        InventoryItem *item = *i;
        if (item->GetGuid() == guid) {
            int points = item->GetOwnershipPoints(owner);
            if (points > best) {
                best = points;
                result = index;
            }
        }
    }
    return result;
}

inline int InventoryItems::GetClothingItemIndex(s16 id)
{
    int index = 0;
    for (InventoryItem **i = mItems.begin(); i != mItems.end(); ++i, ++index) {
        InventoryItem *item = *i;
        if (item->GetCategory() == 3 && item->GetID() == id)
            return index;
    }
    return -1;
}

// Wii: RemoveObjectItem, RemoveOwnableItem, RemoveTokenItem and RemoveClothingItem. Each finds
// the item's place and removes one of it (count of a token). Removing an object or an ownable
// is always true; a token or clothing remove is false when there was none. Removing a token
// with an ID from 0xD5 to 0x112 also unlocks goal-and-unlock entry 0x70 of kind 2.
inline int InventoryItems::RemoveObjectItem(int guid)
{
    int index = GetObjectItemIndex(guid);
    if (index != -1)
        RemoveItem(index, 1);
    return 1;
}

inline int InventoryItems::RemoveOwnableItem(s16 owner, u32 guid)
{
    int index = GetOwnableItemIndex(owner, guid);
    if (index != -1)
        RemoveItem(index, 1);
    return 1;
}

inline int InventoryItems::RemoveTokenItem(s16 id, s16 count)
{
    int index = GetTokenItemIndex(id);
    if (index != -1) {
        RemoveItem(index, count);
        if (id >= 0xD5 && id <= 0x112)
            GetNeighborhood()->GetGoalAndUnlockData()->GrantUnlock(IGoalUnlock::kGoal, 0x70);
        return 1;
    }
    return 0;
}

inline int InventoryItems::RemoveClothingItem(s16 id)
{
    int index = GetClothingItemIndex(id);
    if (index != -1) {
        RemoveItem(index, 1);
        return 1;
    }
    return 0;
}

// Wii: AddOwnableItem by GUID. Unlike the add by object, no on-add tree runs.
inline int InventoryItems::AddOwnableItem(u32 guid)
{
    if (CanHoldMoreNonTokens()) {
        mNonTokenCount++;
        OwnableItem *item = new OwnableItem(guid);
        SetInstanceID(item);
        mItems.push_back(item);
        return 1;
    }
    return 0;
}

// Wii: RunOnRemoveTree. Runs the object's on-remove tree (entry point 0x1F) for the family's
// first member, with the item's place as the parameter. Only ever inlined on PS2, in LoadItemInfo.
inline void InventoryItems::RunOnRemoveTree(Family *family, cXObject *object, s16 index)
{
    FamilyMember *member = family->GetIndexedMember(0);
    Neighbor *neighbor = GetNeighborhood()->FindNeighborByGUID(member->mGUID);
    s16 param = index;
    object->RunTree(kObjEntryOnRemove, neighbor->mID, &param);
}

// Wii: ObjectItem::MakeObject. A new out-of-world object of the item's GUID, with the item's
// three words in the object's variables 0x29, 0xF and 0x27, marked as placed by the player, then
// LoadItemInfo. OwnableItem::MakeObject contains this body, so it is inline here.
inline cXObject *ObjectItem::MakeObjectInline(Family *family, s16 a)
{
    ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(GetGuid());
    s16 id = GetObjectModule()->MakeNewOutOfWorldObject(selector, 0);
    cXObject *object = GetObjectModule()->GetObjectFromID(id);
    object->mVars.WriteVar(0x29, field_0xe);
    object->mVars.WriteVar(0xF, field_0x10);
    object->mVars.WriteVar(0x27, field_0x12);
    object->SetWasPlacedByPlayer(true);
    LoadItemInfo(object, family, a);
    return object;
}

// Wii: ObjectItem::LoadItemInfo. The item's words into the object, then the on-remove tree.
inline void ObjectItem::LoadItemInfoInline(cXObject *object, Family *family, s16 a)
{
    object->mVars.WriteVar(0x29, field_0xe);
    object->mVars.WriteVar(0xF, field_0x10);
    object->mVars.WriteVar(0x27, field_0x12);
    object->SetWasPlacedByPlayer(true);
    InventoryItems::RunOnRemoveTree(family, object, a);
}

inline int InventoryItems::GetTokenItemCountInline(s16 id) const
{
    for (InventoryItem *const *i = mItems.begin(); i != mItems.end(); ++i) {
        InventoryItem *item = *i;
        if (item->GetCategory() == 2 && item->GetID() == id)
            return item->GetCount();
    }
    return 0;
}

#endif
