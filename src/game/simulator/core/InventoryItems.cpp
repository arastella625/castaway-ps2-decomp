#include "game/simulator/core/InventoryItems.h"

#include "game/cas/CasUtils.h"
#include "game/simulator/core/Inventory.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core/ObjectItem.h"
#include "game/simulator/core/OwnableItem.h"
#include "game/simulator/core/TokenItem.h"

// Sets the token's bit in the collected bits. Like HasTokenEverBeenCollected, it lets the word
// one past the end through.
void InventoryItems::MarkTokenAsBeingCollected(s16 id)
{
    int word = id / 32;
    s16 bit = id % 32;
    if (word <= mCollectedWords && mCollectedBits)
        mCollectedBits[word] |= 1 << bit;
}

// Marks the token collected, then adds count to the token's item, or makes one. The add goals
// get the token's ID either way.
int InventoryItems::AddItem(InventoryItem *item)
{
    if (item == 0)
        return 0;
    if (item->GetCategory() == 2) {
        int index = GetTokenItemIndexOutOfLine(item->GetID());
        if (index >= 0) {
            GetItem(index)->IncrementCount(item->GetCount());
            return 1;
        }
    } else if (item->GetCategory() != 3) {
        if (!CanHoldMoreNonTokens())
            return 0;
        mNonTokenCount++;
    }
    SetInstanceID(item);
    mItems.push_back(item);
    return 1;
}

void InventoryItems::AddTokenItem(s16 id, s16 count)
{
    MarkTokenAsBeingCollected(id);
    for (InventoryItem **i = mItems.begin(); i != mItems.end(); ++i) {
        InventoryItem *item = *i;
        if (item->GetCategory() == 2 && item->GetID() == id) {
            item->IncrementCount(count);
            CheckForAddGoals(0, id);
            return;
        }
    }
    TokenItem *item = new TokenItem(id, count);
    if (item) {
        SetInstanceID(item);
        mItems.push_back(item);
        CheckForAddGoals(0, id);
    }
}

// One clothing ID can be a man's and a woman's piece: each one the clothing set has gets its own
// item. Clothing 0x90 also unlocks goal-and-unlock entry 0x20B of kind 2.
void InventoryItems::AddClothingItem(s16 id)
{
    const ClothingItemsRow *row = GetClothingItemsRow(id);
    if (row) {
        Character::eBodyPart part = CasUtils::GetBodyPartByName(row->mBodyPartName);
        if (CasUtils::GetClothingSetIndexByName(true, part, row->mClothingSetName)) {
            ClothingItem *item = new ClothingItem(id, true);
            SetInstanceID(item);
            mItems.push_back(item);
        }
        if (CasUtils::GetClothingSetIndexByName(false, part, row->mClothingSetName)) {
            ClothingItem *item = new ClothingItem(id, false);
            SetInstanceID(item);
            mItems.push_back(item);
        }
        if (id == 0x90)
            GetNeighborhood()->GetGoalAndUnlockData()->GrantUnlock(IGoalUnlock::kGoal, 0x20B);
    }
}

// Takes count off the item at index. When that would leave none, the item is deleted and taken
// out, and if it was an object or an ownable the non-token count goes down.
void InventoryItems::RemoveItem(int index, s16 count)
{
    if (index < (int)mItems.size()) {
        if (mItems[index]->GetCount() - count <= 0) {
            InventoryItem **slot = &mItems[index];
            InventoryItem *item = *slot;
            if (item->GetCategory() != 2 && item->GetCategory() != 3)
                mNonTokenCount--;
            delete item;
            *slot = 0;
            mItems.erase(slot);
        } else {
            mItems[index]->DecrementCount(count);
        }
    }
}

// An object by GUID. A GUID that names a token adds one of that token instead.
int InventoryItems::AddObjectItem(int guid)
{
    s16 token = GetTokenIDFromGUID(guid);
    if (token) {
        AddTokenItem(token, 1);
        return 1;
    }
    if (CanHoldMoreNonTokens()) {
        mNonTokenCount++;
        ObjectItem *item = new ObjectItem(guid);
        SetInstanceID(item);
        mItems.push_back(item);
        CheckForAddGoals(guid, 0);
        return 1;
    }
    return 0;
}

// Wii: object->GetSelector()->GetDefinition(), whose word at +0x1C is the GUID.
static inline int GetObjectGUID(cXObject *object)
{
    return *(int *)&object->mSelector->GetDefinition()[0xe];
}

// An object made from an object in the world. As by GUID, a token's GUID adds the token. The
// family's on-add tree runs with the new item's place.
int InventoryItems::AddObjectItem(cXObject *object)
{
    s16 token = GetTokenIDFromGUID(GetObjectGUID(object));
    if (token) {
        AddTokenItem(token, 1);
        return 1;
    }
    if (CanHoldMoreNonTokens()) {
        mNonTokenCount++;
        ObjectItem *item = new ObjectItem(object);
        SetInstanceID(item);
        mItems.push_back(item);
        RunOnAddTree(mFamily, object, mItems.size() - 1);
        CheckForAddGoals(GetObjectGUID(object), 0);
        return 1;
    }
    return 0;
}

// An ownable made from an object. A family holds at most 0x20 items that aren't tokens; the
// family's on-add tree runs with the new item's place.
int InventoryItems::AddOwnableItem(cXObject *object)
{
    if (CanHoldMoreNonTokens()) {
        mNonTokenCount++;
        OwnableItem *item = new OwnableItem(object);
        SetInstanceID(item);
        mItems.push_back(item);
        RunOnAddTree(mFamily, object, mItems.size() - 1);
        return 1;
    }
    return 0;
}

// Runs the object's on-add tree (entry point 0x1E) for the family's first member, with the new
// item's place as the parameter.
void InventoryItems::RunOnAddTree(Family *family, cXObject *object, s16 index)
{
    FamilyMember *member = family->GetIndexedMember(0);
    Neighbor *neighbor = GetNeighborhood()->FindNeighborByGUID(member->mGUID);
    s16 param = index;
    object->RunTree(kObjEntryOnAdd, neighbor->mID, &param);
}

InventoryItems::InventoryItems() : mItems(eastl::allocator())
{
    const ERQTable *table = GetObjectFolder()->mDatabase->GetTable("InventoryTokens");
    int largest = 1;
    for (u32 i = 0; i < table->count; i++) {
        const InventoryTokens *token = &((const InventoryTokens *)table->rows)[i];
        if (largest < token->mID)
            largest = token->mID;
    }
    mCollectedWords = (largest + 31) / 32;
    mCollectedBits = new s32[mCollectedWords];
    Clear();
}

// Deletes every item and forgets every collected token.
void InventoryItems::Clear()
{
    for (InventoryItem **it = mItems.begin(); it != mItems.end(); ++it) {
        if (*it)
            delete *it;
        *it = 0;
    }
    mNonTokenCount = 0;
    mItems.clear();
    if (mCollectedBits)
        memset(mCollectedBits, 0, mCollectedWords * 4);
}

// The first clothing item of this body part that belongs to the neighbour, or none.
ClothingItem *InventoryItems::GetClothingItem(s16 neighborID, Character::eBodyPart part)
{
    for (InventoryItem **it = mItems.begin(); it != mItems.end(); ++it) {
        ClothingItem *item = (ClothingItem *)*it;
        if (item->GetCategory() == 3 && item->GetBodyPart() == (u32)part &&
            item->field_0xc == neighborID)
            return item;
    }
    return 0;
}

// Picking up one of four objects unlocks a kind-4 goal entry; nine or more of token 0x33 or
// 0x32 unlocks kind-2 entries 0x3EF and 0x3F0, and fewer only plays a sound.
void InventoryItems::CheckForAddGoals(int guid, s16 token)
{
    if (guid == (int)0x4CCD5EF0)
        GetNeighborhood()->GetGoalAndUnlockData()->GrantUnlock(IGoalUnlock::kMotive, 0x14);
    else if (guid == (int)0x2507094B)
        GetNeighborhood()->GetGoalAndUnlockData()->GrantUnlock(IGoalUnlock::kMotive, 0x15);
    else if (guid == (int)0xE1BE7D8B)
        GetNeighborhood()->GetGoalAndUnlockData()->GrantUnlock(IGoalUnlock::kMotive, 0x16);
    else if (guid == (int)0x9515ADA2)
        GetNeighborhood()->GetGoalAndUnlockData()->GrantUnlock(IGoalUnlock::kMotive, 0x17);

    if (token == 0x33) {
        if (GetTokenItemCount(0x33) >= 9)
            GetNeighborhood()->GetGoalAndUnlockData()->GrantUnlock(IGoalUnlock::kGoal, 0x3EF);
        else
            UIAUDIO::Instance()->PlaySound(0x43EDAC16);
    }
    if (token == 0x32) {
        if (GetTokenItemCount(0x32) >= 9)
            GetNeighborhood()->GetGoalAndUnlockData()->GrantUnlock(IGoalUnlock::kGoal, 0x3F0);
        else
            UIAUDIO::Instance()->PlaySound(0x43EDAC16);
    }
}

int InventoryItems::GetTokenItemIndexOutOfLine(s16 id)
{
    return GetTokenItemIndex(id);
}

const InventoryTokens *InventoryItems::GetTokenFromIDOutOfLine(s16 id)
{
    return GetTokenFromID(id);
}

// The name list's FindClothingItemID at this address is wrong: the body is this lookup, rows of
// 0x10 bytes with a signed ID at 0, in the "ClothingItems" table.
const ClothingItemsRow *InventoryItems::GetClothingItemsRowOutOfLine(s16 id)
{
    return GetClothingItemsRow(id);
}

InventoryItems *InventoryItems::GetTribeInventoryOutOfLine()
{
    cXPerson *person = _globals.mPlayerPerson;
    if (!person)
        return 0;
    return person->mNeighbor->GetFamily()->GetInventory();
}

inline int InventoryItems::IsTokenItemInInventory(s16 id) const
{
    return ((InventoryItems *)this)->GetTokenItemIndexOutOfLine(id) != -1;
}

// A tool's tokens follow one another, so the last one held is the best.
int InventoryItems::DoesSimHaveTool(s16 tool, s16 level, s16 &token) const
{
    if (tool == 0) {
        token = 0;
        return 1;
    }
    s16 current = 0;
    s16 last = 0;
    ResolveToolToToken(tool, level, current, last);
    if (current == 0)
        return 0;
    int found = 0;
    do {
        if (IsTokenItemInInventory(current)) {
            found = 1;
            token = current;
        }
        current++;
    } while (current <= last);
    return found;
}

// The number held, or 0. GetTokenItemCount (0x24E2C0) inlined; the name is ours.
static inline int CountToken(InventoryItems *inventory, s16 id)
{
    for (InventoryItem **i = inventory->mItems.begin(); i != inventory->mItems.end(); ++i) {
        InventoryItem *item = *i;
        if (item->GetCategory() == 2 && item->GetID() == id)
            return item->GetCount();
    }
    return 0;
}

// Wii: GimmeAllTools, one of each tool the tribe hasn't got. A cheat.
void InventoryItems::GimmeAllTools()
{
    // Fetched through GetTableOf: with the local's address taken, the copies of it stay.
    const ERQTable *table;
    GetTableOf(GetObjectFolder()->mDatabase, "InventoryTokens", &table);
    if (!table)
        return;
    for (int i = 0; i < (int)table->count; i++) {
        if (((const InventoryTokens *)table->rows)[i].mFlags & 1) {
            if (!CountToken(this, ((const InventoryTokens *)table->rows)[i].mID))
                AddTokenItem(((const InventoryTokens *)table->rows)[i].mID, 1);
        }
    }
}

// Wii: Replenish. Every food and resource held goes up to this many, 999 at most.
void InventoryItems::Replenish(s16 amount)
{
    if (amount > 999)
        amount = 999;
    for (InventoryItem **i = mItems.begin(); i != mItems.end(); ++i) {
        if ((*i)->GetCategory() == 2) {
            InventoryItem *item = *i;
            if (item->IsFood() || item->IsResource()) {
                s16 count = item->GetCount();
                if (count < amount)
                    item->IncrementCount(amount - count);
            }
        }
    }
}

// Wii: GiveBasicItems. Once global 10 is 2 or more, the tribe gets back any of tokens 15, 2 and
// 1 it has run out of.
void InventoryItems::GiveBasicItems()
{
    if (GetSimulator()->GetGlobal(10) >= 2) {
        InventoryItems *tribe = GetTribeInventory();
        if (tribe) {
            if (!CountToken(tribe, 15))
                tribe->AddTokenItem(15, 1);
            if (!CountToken(tribe, 2))
                tribe->AddTokenItem(2, 1);
            if (!CountToken(tribe, 1))
                tribe->AddTokenItem(1, 1);
        }
    }
}

// Wii: GetInitialFamilyInventory, the inventory of family 1, or null.
InventoryItems *InventoryItems::GetInitialFamilyInventory()
{
    Neighborhood *neighborhood = GetNeighborhood();
    if (!neighborhood)
        return 0;
    Family *family = neighborhood->GetFamily(1);
    if (!family)
        return 0;
    return family->GetInventory();
}

// Wii: GetItemByInstanceID. IDs start at 1.
InventoryItem *InventoryItems::GetItemByInstanceID(s16 id)
{
    if (id <= 0)
        return 0;
    for (InventoryItem **i = mItems.begin(); i != mItems.end(); ++i) {
        InventoryItem *item = *i;
        if (item && item->GetInstanceID() == id)
            return item;
    }
    return 0;
}

// Wii: LoadItemInfo, the item at index read back from an object.
void InventoryItems::LoadItemInfo(int index, cXObject *object)
{
    mItems[index]->LoadItemInfo(object, mFamily, index);
}

// Wii: GetDyeTokenID. Colour 2 has no dye; the others are tokens 0x71 to 0x77.
s16 InventoryItems::GetDyeTokenID(Sim::eDyeColor color)
{
    switch (color) {
    case 1:
        return 0x71;
    case 2:
        return 0;
    case 3:
        return 0x72;
    case 4:
        return 0x73;
    case 5:
        return 0x74;
    case 6:
        return 0x75;
    case 7:
        return 0x76;
    case 8:
        return 0x77;
    }
    return 0;
}

InventoryItems::~InventoryItems()
{
    Clear();
    if (mCollectedBits)
        delete[] mCollectedBits;
}

int InventoryItems::RemoveObjectItemOutOfLine(int guid)
{
    return RemoveObjectItem(guid);
}

int InventoryItems::RemoveTokenItemOutOfLine(s16 id, s16 count)
{
    return RemoveTokenItem(id, count);
}

int InventoryItems::RemoveItemByInstanceID(s16 id, s16 count)
{
    if (id <= 0)
        return 0;
    int index = 0;
    for (InventoryItem **i = mItems.begin(); i != mItems.end(); ++i, ++index) {
        if (*i && (*i)->GetInstanceID() == id) {
            RemoveItem(index, count);
            return 1;
        }
    }
    return 0;
}

int InventoryItems::NotifyItemDestroyed(cXObject *object)
{
    return 0;
}

void InventoryItems::GetAllClothingItems(eastl::vector<ClothingItem *, eastl::allocator> &items)
{
    for (InventoryItem **i = mItems.begin(); i != mItems.end(); ++i) {
        InventoryItem *item = *i;
        if (item->GetCategory() == 3)
            items.push_back((ClothingItem *)item);
    }
}

// The neighbour wears the item, and what they wore there belongs to nobody again. 0 when the item
// is for the other sex or someone else wears it.
int InventoryItems::PutOnClothingItem(s16 neighborID, ClothingItem *item)
{
    if (neighborID <= 0 || !item)
        return 0;
    Neighbor *neighbor = GetNeighborhood()->FindNeighborByID(neighborID);
    if (!neighbor)
        return 0;
    CasSimDescription *description = (CasSimDescription *)neighbor->mSelector->mSimDescription;
    if (!description)
        return 0;
    if (item->IsMale() != description->GetFlag(0))
        return 0;
    if (item->field_0xc && item->field_0xc != neighborID)
        return 0;
    SimBodyPart *part = description->GetBodyPart((Character::eBodyPart)item->GetBodyPart());
    if (part->clothingItem == item)
        return 1;
    if (part->clothingItem)
        part->clothingItem->SetNeighborID(0);
    part->CopyFromClothingItem(item);
    part->clothingItem = item;
    item->SetNeighborID(neighborID);
    return neighbor->UpdateSimModel(BitFlags<u32>(1));
}

InventoryItems *InventoryItems::GetInventoryByNeighborID(s16 id)
{
    Neighborhood *neighborhood = GetNeighborhood();
    if (neighborhood == 0)
        return 0;
    Neighbor *neighbor = neighborhood->FindNeighborByID(id);
    if (neighbor == 0)
        return 0;
    Family *family = neighbor->GetFamily();
    if (family == 0)
        return 0;
    return family->GetInventory();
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

int InventoryItems::GetTokenItemCount(s16 id) const
{
    return GetTokenItemCountInline(id);
}

// Nine pieces make the whole, and the finished one stays so.
int InventoryItems::GetTreasureMapPieceCount()
{
    IGoalUnlock *goals = GetNeighborhood()->GetGoalAndUnlockData();
    if (goals && goals->IsCompleted((IGoalUnlock::UnlockType)4, 0x19))
        return 9;
    return GetTokenItemCountInline(0x32);
}

int InventoryItems::GetHieroglyphPieceCount()
{
    IGoalUnlock *goals = GetNeighborhood()->GetGoalAndUnlockData();
    if (goals && goals->IsCompleted((IGoalUnlock::UnlockType)4, 0x18))
        return 9;
    return GetTokenItemCountInline(0x33);
}

int InventoryItems::AddOwnableItem(int guid)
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

void InventoryItems::GetChooseableClothingItems(eastl::vector<ClothingItem *, eastl::allocator> &items,
                                                Character::eBodyPart part, bool male, s16 neighborID)
{
    items.clear();
    for (InventoryItem **it = mItems.begin(); it != mItems.end(); ++it) {
        InventoryItem *item = *it;
        if (item->GetCategory() == 3) {
            ClothingItem *clothing = (ClothingItem *)item;
            if (clothing->GetBodyPart() == part && clothing->IsMale() == male
                && (clothing->field_0xc == 0 || clothing->field_0xc == neighborID))
                items.push_back(clothing);
        }
    }
}

// Wii's name. The other inventory's items move here, and what doesn't fit goes out on the lot.
void InventoryItems::MergeInventories(InventoryItems *other)
{
    eastl::stack<int, eastl::vector<int, eastl::allocator> > moved;
    u32 spare[4]; // unused; the game's frame has room for it
    int index = 0;
    for (InventoryItem **it = other->mItems.begin(); it != other->mItems.end(); ++it) {
        InventoryItem *item = *it;
        if (item->GetCategory() == 2 && !item->IsTool()) {
            s16 id = item->GetID();
            AddTokenItem(id, item->GetCount());
        } else if (AddItem(*it)) {
            moved.push(index);
        }
        index++;
    }
    while (!moved.empty()) {
        other->mItems.erase(&other->mItems[moved.top()]);
        moved.pop();
    }
    other->PlaceAllItemsOnLot();
}

// What is no token and no clothing becomes objects around the mailbox (0xCED26913), in its room
// when there is a place. One that fits nowhere is sold for its price instead.
void InventoryItems::PlaceAllItemsOnLot()
{
    cXObject *mailbox = GetObjectModule()->GetObjectByGUID(0xced26913);
    s16 index = 0;
    for (InventoryItem **it = mItems.begin(); it != mItems.end(); ++it, index++) {
        InventoryItem *item = *it;
        if (item->GetCategory() == 2 || item->GetCategory() == 3)
            continue;
        cXObject *object = item->MakeObject(mFamily, index);
        FTilePt tile(1, 1);
        int level = 1;
        if (mailbox) {
            tile = mailbox->GetLocationRef();
            level = mailbox->GetLevelOutOfLine();
        }
        FindGoodLocationParams params;
        params.SetStartLocation(tile, level);
        params.SetPreferEmptyTiles(true);
        params.SetEditableTilesOnly(true);
        params.SetStayInRoom(true);
        s16 flags = object->GetData(0x2a);
        object->SetData(0x2a, flags | 3);
        int found = object->FindGoodLocation(params, &tile);
        if (!found) {
            params.SetStayInRoom(false);
            found = object->FindGoodLocation(params, &tile);
        }
        if (found) {
            if (object->CanPlace(tile, level, 0, 0)) {
                object->Place(tile, level, 0, 0);
                object->ForceLocation();
            } else {
                found = 0;
            }
            object->SetData(0x2a, flags);
        }
        if (!found) {
            int price = object->mDef[0x12];
            GetSimulator()->SetFunds(GetSimulator()->GetFunds() + price);
            GetObjectModule()->AddToKillQueue(object->mID, true);
        }
    }
    Clear();
}
