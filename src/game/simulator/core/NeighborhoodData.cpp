#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/cXPerson.h"

// Wii: Neighbor::GetFriendCount, inlined twice here.
static inline int FriendCount(Neighbor *neighbor)
{
    if (neighbor->mDirty)
        neighbor->RecalculateRelationshipData();
    return neighbor->mFriendCount;
}

int Neighborhood::GetNeighborData(s16 id, s16 data, const s16 **ref)
{
    Neighbor *neighbor = FindNeighborByIDInline(id);
    if (ref)
        *ref = 0;
    if (!neighbor)
        return 0;
    switch (data) {
    case 0: { // the object ID of the person on the lot
        cXPerson *found = 0;
        ObjectModule *module = GetObjectModule();
        int count = module->GetNumPeople();
        for (int i = 0; i < count; i++) {
            cXPerson *person = module->GetPeople(i);
            if (person && person->GetSelector() == neighbor->GetSelector()) {
                found = person;
                goto done;
            }
        }
    done:
        if (found)
            return found->mID;
        return 0;
    }
    case 1: { // whether the family of this lot has them
        Family *family = GetHouse()->GetFamily();
        if (!family)
            return 0;
        return family->TestMember(neighbor->GetSelector()->GetGUID());
    }
    case 2:
        return neighbor->GetNeighborPersonData(0x25);
    case 3:
        return 0;
    case 4:
        return 0;
    case 5:
        return FriendCount(neighbor);
    case 10:
        return 0;
    case 6: // their family's house
        for (Family **it = mFamilies.begin(); it != mFamilies.end(); ++it) {
            if ((*it)->TestMember(neighbor->GetGUIDInline()))
                return (s16)(*it)->GetHouseNumber();
        }
        return 0;
    case 7: { // whether that house has a phone
        s16 number = neighbor->GetNeighborPersonData(0x28);
        if (!number)
            return 0;
        Family *family = GetFamily((int)number);
        if (!family || !family->GetHouseNumber())
            return 0;
        return family->GetHasPhone() != 0;
    }
    case 8: { // a baby
        s16 number = neighbor->GetNeighborPersonData(0x28);
        if (!number)
            return 0;
        Family *family = GetFamily((int)number);
        if (!family || !family->GetHouseNumber())
            return 0;
        return family->GetHasBaby() != 0;
    }
    case 9:
        return FriendCount(neighbor);
    }
    return 0;
}
