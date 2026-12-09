#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core2/RelMatrix.h"
#include "game/simulator/core2/FamilyImpl.h"

int Neighborhood::GetNumFamilies()
{
    return mFamilies.size();
}

Family *Neighborhood::GetFamilyByIndex(int index)
{
    return mFamilies[index];
}

// Not matched: 6 of 15 words, all register names. The game keeps the list's start in v1 and
// runs the index through v0 after the size test, and leaves the branch's delay slot empty
// where this loads the start into it. Eight spellings tried (two tests or one, a named
// result, a local set on both paths, begin()[id - 1], a signed size, the index computed
// first, a pointer to the slot); the local set on both paths gives the game's registers but
// adds a copy at the end. The same lookup is inlined in InterpValue, TryLotTransition and
// TryFamilyInventory, where the game copies the result through a temporary.
#ifdef NON_MATCHING
// The neighbour with this ID, which is its place plus one, or null.
Neighbor *Neighborhood::FindNeighborByID(int id)
{
    if (id <= 0 || mNeighbors.size() < (unsigned int)id)
        return 0;
    return mNeighbors[id - 1];
}
#endif

// Wii: FindNeighborByGUID. 0 finds nothing; otherwise the first neighbour with the GUID,
// though the loop runs to the end.
Neighbor *Neighborhood::FindNeighborByGUID(int guid)
{
    if (guid == 0)
        return 0;
    Neighbor *found = 0;
    for (Neighbor **it = mNeighbors.begin(); it != mNeighbors.end(); ++it) {
        if (*it && (*it)->field_0x8 == guid && !found)
            found = *it;
    }
    return found;
}

// Wii: FindNeighborByType, the first neighbour made from this selector.
Neighbor *Neighborhood::FindNeighborByType(const ObjSelector *selector)
{
    Neighbor *found = 0;
    for (Neighbor **it = mNeighbors.begin(); it != mNeighbors.end(); ++it) {
        if (*it && (*it)->mSelector == selector && !found)
            found = *it;
    }
    return found;
}

// Wii: RemoveNeighborRelationships. Every neighbour forgets this one, then this one's own
// relationships are cleared (Neighbor::RemoveAllRelationships, inlined).
void Neighborhood::RemoveNeighborRelationships(Neighbor *neighbor)
{
    s16 id = neighbor->GetID();
    for (Neighbor **it = mNeighbors.begin(); it != mNeighbors.end(); ++it) {
        if (*it)
            (*it)->mRelations->RemoveArray(id);
    }
    neighbor->mRelations->Clear();
}
int Neighbor::GetGUID() const
{
    return field_0x8;
}

void Neighbor::SetNeighborPersonData(int index, s16 value)
{
    mPersonData[index] = value;
}

int Neighbor::GetSimType() const
{
    return GetSimTypeInline();
}

bool Neighbor::IsPet() const
{
    int type = GetSimTypeInline();
    return type >= 2 && type <= 4;
}

bool Neighbor::IsDog() const
{
    int type = GetSimTypeInline();
    return type == 3 || type == 4;
}

bool Neighbor::IsCat() const
{
    return GetSimTypeInline() == 2;
}

bool Neighbor::IsChimp() const
{
    return GetSimTypeInline() == 1;
}

bool Neighbor::IsBoar() const
{
    return GetSimTypeInline() == 5;
}

// Wii: gArchValueMultiplier, what a lot's architecture counts for in a family's net worth.
extern float gArchValueMultiplier; // 0x510968

// Funds plus house value; for the family living on the lot being played, the simulator's live
// figures instead.
int Neighborhood::GetFamilyNetWorth(Family *family)
{
    int funds = family->GetFunds();
    int value = ((FamilyImpl *)family)->mHouseValue;
    if (mCurrentHouse && family->GetHouseNumber() == mCurrentHouse) {
        cSimulator *sim = GetSimulator();
        value = sim->GetObjectsValue() + (int)(sim->GetArchValue() * gArchValueMultiplier) +
                sim->GetLotValue();
        funds = sim->GetFunds();
    }
    return funds + value;
}

// Wii: GetFamilyFriendsCount, the family's friend count, recounted first when it is stale.
int Neighborhood::GetFamilyFriendsCount(Family *family)
{
    FamilyImpl *impl = (FamilyImpl *)family;
    if (impl->mFriendCountDirty)
        UpdateFamilyFriendsCount(family);
    return impl->mFriendCount;
}
