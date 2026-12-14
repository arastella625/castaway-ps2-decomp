#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/FixedWorld.h"
#include "common/EGlobal.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/animation/SAnimator2.h"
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

Neighbor::~Neighbor()
{
    RelMatrix::DestroyInstance(mRelations);
}

RelMatrix *Neighbor::GetRelations() const
{
    return mRelations;
}

// The version of the person data that DoStream writes.
int Neighbor::GetLatestPersDataVersion()
{
    return 9;
}

bool Neighbor::IsCharacter()
{
    return mSelector && mSelector->FromUserObject();
}

// The copy is one conditional expression; written as an early return it adds a branch to the
// epilogue. The inlined body (Neighborhood.h) sets one result on both sides of an else, which
// the tests below need for the `& flag` both paths share.
int Neighbor::GetMiscRelFlags(s16 id) const
{
    return mRelations->GetArraySize(id) < 2 ? 0 : mRelations->GetValue(id, 1);
}

bool Neighbor::IsMarriedTo(Neighbor *other) const
{
    if (other && !IsPet() && !other->IsPet())
        return GetMiscRelFlag(other, 0x10);
    return false;
}

bool Neighbor::IsMasterTo(Neighbor *other) const
{
    if (other && other->IsDog() && !IsPet())
        return other->GetMiscRelFlag(this, 1);
    return false;
}

bool Neighbor::IsMineTo(Neighbor *other) const
{
    if (other && other->IsCat() && !IsPet())
        return other->GetMiscRelFlag(this, 1);
    return false;
}

bool Neighbor::IsPackTo(Neighbor *other) const
{
    if (other && other->IsDog())
        return other->GetMiscRelFlag(this, 2);
    return false;
}

bool Neighbor::GetRelationship(const Neighbor *other, int &value) const
{
    if (!other) {
        value = 0;
        return false;
    }
    return GetRelationshipById(other->GetID(), value);
}

bool Neighbor::GetRelationshipById(int id, int &value) const
{
    if (!mRelations->GetArraySize(id)) {
        value = 0;
        return false;
    }
    value = mRelations->GetValue(id, 0);
    return true;
}

void Neighbor::SetSimType(PersistentData::tSimType type)
{
    SetNeighborPersonData(0x2c, type);
}

bool Neighbor::UpdateSimModel(BitFlags<u32> changed)
{
    if (!mSelector->mSimDescription)
        return false;
    if (!mPerson)
        return false;
    ESim *sim = (ESim *)mPerson->mESimPerson;
    if (!sim)
        return false;
    if (changed[1] || changed[0])
        sim->UpdateSimModel();
    return true;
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

// 0x24A7E0. Wii: GetFamily, slot 2 of House's vtable.
Family *House::GetFamily()
{
    return mFamily;
}

// 0x24C0E8. Wii: RefreshHouse, the rooms and the lot's figures again after the house changed.
void House::RefreshHouse()
{
    GetRoomManager()->AllRoomsScoreChanged();
    GetFixedWorld()->ComputeRooms(0);
    GetRoomManager()->ComputeRooms();
    _globals.RecalcHouse();
    GetHouse()->ComputeAndStoreLotData();
}

// 0x24C148. Wii: IsNative.
bool House::IsNative(cXPerson *person)
{
    Family *family = GetHouse()->GetFamily();
    if (family && family->TestMember(person))
        return true;
    return false;
}

// 0x24C1B8. Wii: IsResident, the same test.
bool House::IsResident(cXPerson *person)
{
    Family *family = GetHouse()->GetFamily();
    if (family && family->TestMember(person))
        return true;
    return false;
}

// 0x24C228. Wii: EnterLiveMode.
void House::EnterLiveMode()
{
    GetRoomManager()->ClearRoomPartitions();
    GetRoomManager()->AllRoomsScoreChanged();
    GetRoomManager()->ComputeRooms();
    GetObjectModule()->InvalidateAllRoutes();
    ComputeAndStoreLotData();
}

// 0x24C280. Wii: PrepareForBudgetWindow. Mode 1 keeps the figures as they are.
void House::PrepareForBudgetWindow()
{
    if (GetSimulator()->GetMode() != 1)
        ComputeAndStoreLotData();
}
