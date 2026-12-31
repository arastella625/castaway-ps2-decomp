#include "game/simulator/core/cXObject.h"

#include "game/Weather.h"
#include "game/cas/CasSimDescription.h"
#include "game/cas/SimBodyPart.h"
#include "game/simulator/core/ClothingItem.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/StackElem.h"
#include "game/simulator/core2/TreeSim.h"
#include "game/simulator/core2/cXPerson.h"

#define OBJECT_ERROR_CHECK(condition, code) TREE_CHECK(this, condition, code, return -1)
// The later operand reads have their test outside the check's loop, which moves the labels.

// Wii: ManageClothingParam. The accessors are the Wii's.
class ManageClothingParam {
public:
    s16 mLocationData; // 0x00
    s16 mValueData;    // 0x02
    u8 mLocationOwner; // 0x04
    u8 mValueOwner;    // 0x05
    u8 mOperation;     // 0x06

    s16 GetLocationData() const { return mLocationData; }
    s16 GetValueData() const { return mValueData; }
    u8 GetLocationOwner() const { return mLocationOwner; }
    u8 GetValueOwner() const { return mValueOwner; }
    u8 GetOperation() const { return mOperation; }
};

inline ClothingItem *InventoryItems::GetClothingItemInline(s16 neighborID, Character::eBodyPart part)
{
    for (InventoryItem **it = mItems.begin(); it != mItems.end(); ++it) {
        ClothingItem *item = (ClothingItem *)*it;
        if (item->GetCategory() == 3 && item->GetBodyPart() == (u32)part && item->field_0xc == neighborID)
            return item;
    }
    return 0;
}

// The item with this ID for this sex that the neighbour wears or nobody does.
inline ClothingItem *InventoryItems::GetChoosableClothingItemByID(s16 id, s16 neighborID, bool male)
{
    for (InventoryItem **it = mItems.begin(); it != mItems.end(); ++it) {
        ClothingItem *item = (ClothingItem *)*it;
        if (item->GetCategory() == 3 && item->GetID() == id && item->IsMale() == male
            && (item->field_0xc == 0 || item->field_0xc == neighborID))
            return item;
    }
    return 0;
}

inline s16 InventoryItems::GetClothingCount(s16 id)
{
    s16 count = 0;
    for (InventoryItem **it = mItems.begin(); it != mItems.end(); ++it) {
        InventoryItem *item = *it;
        if (item->GetCategory() == 3 && item->GetID() == id)
            count++;
    }
    return count;
}

inline void InventoryItems::RepairAllClothingItemsToFull()
{
    for (InventoryItem **it = mItems.begin(); it != mItems.end(); ++it) {
        InventoryItem *item = *it;
        if (item->GetCategory() == 3)
            ((ClothingItem *)item)->RepairToFull();
    }
}

inline void InventoryItems::RepairClothingItem(s16 neighborID, Character::eBodyPart part)
{
    Neighbor *neighbor = GetNeighborhood()->FindNeighborByID(neighborID);
    if (neighbor) {
        CasSimDescription *description = (CasSimDescription *)neighbor->GetSelector()->mSimDescription;
        if (description) {
            BitFlags<u32> changed = description->Repair(part);
            neighbor->UpdateSimModel(changed);
        }
    }
}

inline s32 InventoryItems::IsClothingDamaged(s16 neighborID, Character::eBodyPart part)
{
    Neighbor *neighbor = GetNeighborhood()->FindNeighborByID(neighborID);
    if (!neighbor)
        return 0;
    CasSimDescription *description = (CasSimDescription *)neighbor->GetSelector()->mSimDescription;
    if (!description)
        return 0;
    return description->GetBodyPart(part)->GetIsDamaged();
}

// Reads, damages, repairs, puts on or counts the clothes of the stack object's Sim. The location is
// a body part (an index into the list here), a clothing ID or an amount of damage.
long cXObject::TryManageClothing(StackElem *elem, XPrimParam *primParam)
{
    ManageClothingParam *param = (ManageClothingParam *)primParam;
    Character::eBodyPart parts[10] = {
        (Character::eBodyPart)0x1e, (Character::eBodyPart)0x1f, (Character::eBodyPart)0x20,
        (Character::eBodyPart)0x21, (Character::eBodyPart)0x1d, (Character::eBodyPart)0x22,
        (Character::eBodyPart)0x24, (Character::eBodyPart)0x23, (Character::eBodyPart)0x1c,
        (Character::eBodyPart)0x1b};
    long result = 1;
    cXObject *object = mModule->GetObjectFromID(elem->mStackObject);
    OBJECT_ERROR_CHECK(object, 0x15);
    cXPerson *person = object->GetPerson();
    OBJECT_ERROR_CHECK(person, 0x1c);
    s16 neighborID = person->GetNeighborID();
    InventoryItems *inventory = person->mNeighbor->GetFamilyInline()->GetInventory();
    long found;
    s16 location = 0;
    s16 value = 0;
    u8 operation = param->GetOperation();
    found = InterpValue(param->GetLocationOwner(), param->GetLocationData(), 0, 0, &location, 0);
    OBJECT_ERROR_CHECK(found != -1, 9);
    const s16 *ref = 0;
    ClothingItem *item;
    switch (operation) {
    case 0: {
        OBJECT_ERROR_CHECK(location >= 0 && location < 10, 0x6f);
        item = inventory->GetClothingItemInline(neighborID, parts[location]);
        found = InterpValue(param->GetValueOwner(), param->GetValueData(), &ref, 0, &value, 0);
        OBJECT_ERROR_CHECK(found != -1, 9);
        OBJECT_ERROR_CHECK(ref, 0x13);
        s16 id;
        if (!item)
            id = 0;
        else
            id = item->GetID();
        InterpWriteValue(param->GetValueOwner(), param->GetValueData(), &ref, id);
        break;
    }
    case 1: {
        found = InterpValue(param->GetValueOwner(), param->GetValueData(), 0, 0, &value, 0);
        if (found == -1)
            OBJECT_ERROR_CHECK(false, 9);
        Weather::DamageEvent event;
        event.amounts[1] = location;
        event.amounts[0] = value;
        person->ApplyDamage(event, 1);
        break;
    }
    case 3:
        if (location == -1) {
            inventory->RepairAllClothingItemsToFull();
            return 1;
        }
        OBJECT_ERROR_CHECK(location >= 0 && location < 10, 0x6f);
        inventory->RepairClothingItem(neighborID, parts[location]);
        break;
    case 4: {
        OBJECT_ERROR_CHECK(location >= 0 && location < 10, 0x6f);
        item = inventory->GetClothingItemInline(neighborID, parts[location]);
        found = InterpValue(param->GetValueOwner(), param->GetValueData(), &ref, 0, &value, 0);
        if (found == -1)
            OBJECT_ERROR_CHECK(false, 9);
        // The test leaves no code, but it is why the lookup's result is kept.
        s16 id = 0;
        if (item)
            id = 0;
        InterpWriteValue(param->GetValueOwner(), param->GetValueData(), &ref, id);
        break;
    }
    case 2:
        OBJECT_ERROR_CHECK(location >= 0 && location < 10, 0x6f);
        if (inventory->IsClothingDamaged(neighborID, parts[location]) == 1)
            result = 1;
        else
            result = 0;
        break;
    case 5: {
        s16 id = location;
        OBJECT_ERROR_CHECK(id > 0, 0x70);
        ClothingItem *item = inventory->GetChoosableClothingItemByID(id, neighborID, person->IsMale());
        if (!item)
            return 0;
        if (item->field_0xc == neighborID)
            return 1;
        if (inventory->PutOnClothingItem(neighborID, item))
            return 1;
        return 0;
    }
    case 6: {
        s16 id = location;
        OBJECT_ERROR_CHECK(id > 0, 0x70);
        found = InterpValue(param->GetValueOwner(), param->GetValueData(), &ref, 0, &value, 0);
        if (found == -1)
            OBJECT_ERROR_CHECK(false, 9);
        InterpWriteValue(param->GetValueOwner(), param->GetValueData(), &ref, inventory->GetClothingCount(id));
        break;
    }
    }
    return result;
}
