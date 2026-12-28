// GoalUnlock's destructor is inline in ~Neighborhood (GoalUnlock.h).
#define GOALUNLOCK_DTOR_INLINE inline
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/FixedWorld.h"
#include "common/EGlobal.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/animation/SAnimator2.h"
#include "game/simulator/core2/RelMatrix.h"
#include "game/simulator/core2/ReconObject.h"
#include "game/simulator/core2/FamilyImpl.h"
#include "game/GameData.h"
#include "game/cas/CasSimDescription.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/simulator/utility/Random.h"
#include "game/SimCache.h"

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

// Wii: ~Neighborhood. The families are deleted here (Wii: Family::DestroyInstance on each); the
// neighbours go in NeighborList's destructor, and the Sim cache in its own.
Neighborhood::~Neighborhood()
{
    for (Family **it = mFamilies.begin(); it != mFamilies.end(); ++it) {
        Family *family = *it;
        if (family)
            delete family;
    }
    mFamilies.clear();
    // The member's destructor, as the game calls it after the body.
    ((SimCache *)mSimCache)->~SimCache();
}

// Wii: FindNeighborByGUID. 0 finds nothing; otherwise the first neighbour with the GUID,
// though the loop runs to the end.
inline Neighbor *Neighborhood::FindNeighborByGUIDInline(int guid)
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

Neighbor *Neighborhood::FindNeighborByGUID(int guid)
{
    return FindNeighborByGUIDInline(guid);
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
inline void Neighborhood::RemoveNeighborRelationshipsInline(Neighbor *neighbor)
{
    s16 id = neighbor->GetID();
    for (Neighbor **it = mNeighbors.begin(); it != mNeighbors.end(); ++it) {
        if (*it)
            (*it)->mRelations->RemoveArray(id);
    }
    neighbor->mRelations->Clear();
}
void Neighborhood::RemoveNeighborRelationships(Neighbor *neighbor)
{
    RemoveNeighborRelationshipsInline(neighbor);
}

Family *Neighbor::GetFamily()
{
    return GetFamilyInline();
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

inline bool Neighbor::IsCharacterInline()
{
    return mSelector && mSelector->FromUserObject();
}

bool Neighbor::IsCharacter()
{
    return IsCharacterInline();
}

// Everyone made from a character whose family lives on the islands: families 1 to 7.
int Neighborhood::GetNumberOfPeopleOnIslands()
{
    int count = 0;
    for (Neighbor **it = mNeighbors.begin(); it != mNeighbors.end(); ++it) {
        Neighbor *neighbor = *it;
        if (neighbor && neighbor->IsCharacterInline()) {
            int number = neighbor->GetFamilyInline()->GetNumber();
            if (number >= 1 && number <= 7)
                count++;
        }
    }
    return count;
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

// Wii: Save. The neighborhood's own record (0x4E474248) with variable 0x23 swapped for the save,
// then the neighbors (0x4E425253), each family (the current house's gets its value first), and the
// object folder.
int Neighborhood::Save(NghResFile *file, int version)
{
    cSimulator *sim = GetSimulator();
    file->FlushCharacterData(false);
    file->FlushNeighborData();
    // Stored directly: through SetNeighborhoodVar's s16 the value would be sign-extended first.
    if (sim->GetGlobal(0x1a))
        mVars[2] = mCurrentHouse;
    s16 saved = GetNeighborhoodVar(0x23);
    SetNeighborhoodVar(0x23, field_0x154);
    int result = ReconSaveObject(this, file, 0x4E474248, 1, version);
    SetNeighborhoodVar(0x23, saved);
    if (result == 0) {
        ResetRelMatrixStats();
        result = ReconSavePtrVector<Neighbor>(mNeighbors, file, 0x4E425253, 1, version);
        LogRelMatrixStats();
    }
    for (Family **it = mFamilies.begin(); it != mFamilies.end(); ++it) {
        if ((*it)->GetHouseNumber() && (*it)->GetHouseNumber() == mCurrentHouse)
            (*it)->SetHouseValue(sim->GetObjectsValue() + (int)(sim->GetArchValue() * gArchValueMultiplier) +
                                 sim->GetLotValue());
        GetFamilyFriendsCount(*it);
        (*it)->SaveFamily(file, version);
    }
    gObjectFolder->Save(file);
    gObjectFolder->SaveUserData(file);
    return result;
}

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

// The motives are cleared twice: Motives() already calls Init.
Neighbor::Neighbor() : mSelector(0), mFriendCount(0), mType2Count(0)
{
    mDirty = 1;
    mRelations = RelMatrix::CreateInstance();
    mMotives.InitInline();
}

inline Neighbor::Neighbor(s16 id, ObjSelector *selector) : mID(id), mSelector(selector)
{
    field_0x8 = mSelector->GetGUID();
    mRelations = RelMatrix::CreateInstance();
    selector->GetShortFilename(&mName);
    CasSimDescription *description = (CasSimDescription *)selector->mSimDescription;
    if (description)
        SetSimType((PersistentData::tSimType)description->GetSimType());
    else
        SetSimType(PersistentData::kSimTypeHuman);
}

// 0x202F30. Wii: ResetInterests, the clearing of mood, then each field. 0x40 in word 0x2A is
// the just-created flag (Wii: SetJustCreated).
void Neighbor::InitDefaultValues()
{
    s16 *data = mPersonData;
    if (!IsPetInline())
        Interests::SetInterests(data);
    mMotives.mMotives[0] = 0.0f;
    mMotives.mOldMotives[0] = 0.0f;
    SetNeighborPersonData(8, 0);
    SetNeighborPersonData(9, 0);
    SetNeighborPersonData(0xa, 0);
    SetNeighborPersonData(0xb, 0);
    SetNeighborPersonData(0xc, 0);
    SetNeighborPersonData(0xd, 0);
    SetNeighborPersonData(0xe, 0);
    SetNeighborPersonData(0xf, 0);
    SetNeighborPersonData(0x10, 0);
    SetNeighborPersonData(0x11, 0);
    SetNeighborPersonData(0x22, 0);
    SetNeighborPersonData(0x20, 0);
    SetNeighborPersonData(0x21, 0);
    SetNeighborPersonData(0x23, 0);
    GetNeighborhood()->RemoveNeighborRelationships(this);
    SetJustCreated(true);
}

// 0x201928. Constants 0x132 of the global file: a lowest and a highest value for each level from
// 1 up, then the two memory thresholds. Levels 7 and 8 are stored the other way round there.
void GatherRelationshipLevelValues()
{
    ObjectDataBehaviorConstants *constants =
        GetObjectFolder()->GetNamespaceSelector(sGlobNamespaceID)->GetBehaviorConstantsInline(0x132);
    int i;
    for (i = 0; i < 10; i++) {
        Neighbor::sRelationshipLevelMin[i] = constants->GetValue((i - 1) * 2);
        Neighbor::sRelationshipLevelMax[i] = constants->GetValue((i - 1) * 2 + 1);
    }
    Neighbor::sCrushMemoryThreshold = constants->GetValue((i - 1) * 2);
    Neighbor::sLoverMemoryThreshold = constants->GetValue((i - 1) * 2 + 1);
    eastl::swap(Neighbor::sRelationshipLevelMin[8], Neighbor::sRelationshipLevelMin[7]);
    eastl::swap(Neighbor::sRelationshipLevelMax[8], Neighbor::sRelationshipLevelMax[7]);
}

// Wii: kInterestCutoffs, the highest value of each of the four bands interests come from.
extern const s16 kInterestCutoffs[4]; // 0x4BCA98
extern const int kInterestFields[14]; // 0x4925B0  the person data each interest is in; name ours

// 0x2016F0. Three values from each band, five from the third, dealt out at random.
void Interests::SetInterests(s16 *personData)
{
    int counts[4];
    s16 values[14];
    int fields[14];
    int i;
    for (i = 0; i < 14; i++)
        fields[i] = kInterestFields[i];
    for (i = 0; i < 4; i++)
        counts[i] = 3;
    counts[2] += 2;
    int n = 0;
    for (i = 0; i < 4; i++) {
        for (int j = 0; j < counts[i]; j++) {
            int low = i > 0 ? kInterestCutoffs[i - 1] + 1 : 0;
            int range = kInterestCutoffs[i] - (i > 0 ? kInterestCutoffs[i - 1] : -1);
            values[n] = SRand(range) + low;
            n++;
        }
    }
    int left = 14;
    for (i = 0; i < 14; i++) {
        n = SRand(left);
        personData[fields[n]] = values[i];
        if (n < left - 1)
            fields[n] = fields[left - 1];
        left--;
    }
}

// 0x201DE0
void Neighbor::RecalculateRelationshipData()
{
    if (mDirty) {
        s16 id = 0;
        while ((id = GetNeighborhood()->GetNextNeighborID(id)) != 0) {
            Neighbor *other = GetNeighborhood()->FindNeighborByID(id);
            if (other && other != this && other->IsCharacterInline() && other->GetNeighborPersonData(0x28)) {
                RelMatrix *relations = mRelations;
                int otherID = other->GetID();
                if (relations->GetArraySize(otherID))
                    relations->GetValue(otherID, 0);
            }
        }
        mFriendCount = CountRelationshipsOfType(6, false);
        mType2Count = CountRelationshipsOfType(2, false);
        mDirty = 0;
    }
}

// Wii: a function-local static of the function below.
extern int sLevelsGathered; // 0x4925E8, name ours

// 0x201F08. 9 a lover and 8 a crush, by value and by memory 5 or 6; otherwise the first level
// from 2 to 7 but 5 whose range holds the value, or 4.
int Neighbor::CalculateRelationshipLevel(int value, int flags)
{
    if (!sLevelsGathered) {
        GatherRelationshipLevelValues();
        sLevelsGathered = 1;
    }
    if (value >= sRelationshipLevelMin[9] && value <= sRelationshipLevelMax[9] &&
        GetIndividualMemory(flags, 5) >= sLoverMemoryThreshold)
        return 9;
    if (value >= sRelationshipLevelMin[8] && value <= sRelationshipLevelMax[8] &&
        GetIndividualMemory(flags, 6) >= sCrushMemoryThreshold)
        return 8;
    for (int i = 2; i < 8; i++) {
        if (i != 5 && value >= sRelationshipLevelMin[i] && value <= sRelationshipLevelMax[i])
            return i;
    }
    return 4;
}

// 0x202058. A row shorter than one value is a stranger's: level 4.
int Neighbor::CalculateRelationshipLevel(Neighbor *other) const
{
    int size = mRelations->GetArraySize(other->GetID());
    int flags = 0;
    if (size > 2)
        flags = mRelations->GetValue(other->GetID(), 2);
    int value;
    if (size > 0)
        value = mRelations->GetValue(other->GetID(), 0);
    else
        return 4;
    return CalculateRelationshipLevel(value, flags);
}

// 0x203430
void NeighborList::DeleteAll()
{
    for (Neighbor **it = begin(); it != end(); ++it)
        Neighbor::DestroyInstance(*it);
    do {
        eastl::vector<Neighbor *, eastl::allocator> empty(eastl::allocator("NeighborList"));
        empty.swap(*this);
    } while (0);
}

// 0x203868
void Neighborhood::Unload()
{
    _gd.UnloadPlayerFamilyThumbnails();
    mNeighbors.DeleteAll();
    GetObjectFolder()->DeleteUserSelectors();
    GetObjectFolder()->DeleteSelectorAnimLists();
    for (Family **it = mFamilies.begin(); it != mFamilies.end(); ++it)
        delete *it;
    do {
        eastl::vector<Family *, eastl::allocator> empty(eastl::allocator("Neighborhood"));
        empty.swap(mFamilies);
    } while (0);
}

// 0x204108. Every neighbour's person data 0x28 is its family's number, 0 without one.
void Neighborhood::UpdateFamilyNumbers()
{
    for (Neighbor **it = mNeighbors.begin(); it != mNeighbors.end(); ++it) {
        if (*it)
            (*it)->SetNeighborPersonDataInline(0x28, 0);
    }
    for (Family **it = mFamilies.begin(); it != mFamilies.end(); ++it) {
        for (int i = 0; i < (*it)->CountMembers(); i++) {
            Neighbor *neighbor = FindNeighborByGUID((*it)->GetIndexedMember(i)->GetGUID());
            if (neighbor)
                neighbor->SetNeighborPersonDataInline(0x28, (*it)->GetNumber());
        }
    }
}

// 0x2047D0. The first free place in the list, or a new one at the end. An ID is the place
// plus one.
Neighbor *Neighborhood::AddNewNeighbor(ObjSelector *selector)
{
    if (!selector)
        return 0;
    int id = 0;
    for (Neighbor **it = mNeighbors.begin(); it != mNeighbors.end(); ++it) {
        if (!*it)
            id = it - mNeighbors.begin() + 1;
    }
    if (id == 0) {
        mNeighbors.push_back(0);
        id = mNeighbors.size();
    }
    Neighbor *neighbor = new Neighbor(id, selector);
    mNeighbors[id - 1] = neighbor;
    return neighbor;
}

// 0x204B38. Command 0x91 tells every commander first.
void Neighborhood::RemoveNeighbor(Neighbor *neighbor)
{
    s16 id = neighbor->GetID();
    GlobalDispatchInline(0x91, id);
    mNeighbors[id - 1] = 0;
    RemoveNeighborRelationshipsInline(neighbor);
    Neighbor::DestroyInstance(neighbor);
}

// 0x205048. The first number from 1 that no family has, or -1.
int Neighborhood::GetNextUnusedFamilyNum()
{
    int count = NghResFile::GetNumModifiableFamilies() + 1;
    eastl::vector<int, eastl::allocator> used(eastl::allocator("Neighborhood"));
    used.resize(count);
    memset(&used[0], 0, count * sizeof(int));
    for (Family **it = mFamilies.begin(); it != mFamilies.end(); ++it) {
        int number = (*it)->GetNumber();
        if (number < count && number >= 1)
            used[number] = 1;
    }
    for (int i = 1; i < count; i++) {
        if (!used[i])
            return i;
    }
    return -1;
}

// 0x2054F8. Only a family with a number and no house can go.
int Neighborhood::RemoveFamily(Family *family)
{
    if (!family->GetNumber())
        return -1;
    if (family->GetHouseNumber())
        return -1;
    for (Family **it = mFamilies.begin(); it != mFamilies.end(); ++it) {
        if (*it == family) {
            mFamilies.erase(it);
            delete family;
            return 0;
        }
    }
    return -1;
}

// 0x2055D8
int Neighborhood::AddToFamily(Neighbor *neighbor, Family *family)
{
    if (family->TestMember(neighbor->field_0x8))
        return -1;
    family->AddMember(neighbor->field_0x8);
    UpdateInstanceVisitorTypes();
    if (!family->GetMemberByGUID(neighbor->field_0x8))
        return -1;
    neighbor->SetNeighborPersonDataInline(0x28, family->GetNumber());
    neighbor->SetNeighborPersonDataInline(0x29, 0);
    family->SetFriendCountDirty(true);
    return 0;
}

// 0x2056A8
int Neighborhood::RemoveFromFamily(Neighbor *neighbor, bool a)
{
    s16 number = neighbor->GetNeighborPersonData(0x28);
    if (!number)
        return -1;
    Family *family = GetFamilyInline(number);
    if (!family)
        return -1;
    if (!family->GetMemberByGUID(neighbor->field_0x8))
        return -1;
    neighbor->SetNeighborPersonDataInline(0x28, 0);
    family->RemoveMember(neighbor->field_0x8);
    UpdateInstanceVisitorTypes();
    ((FamilyImpl *)family)->mFriendCountDirty = 1;
    if (_gd.mHud) {
        if (a)
            _gd.mHud->RelationshipChangeOccured(0);
        else
            _gd.mHud->RelationshipChangeOccured(-1);
    }
    return 0;
}

// 0x2057E0. Nobody in a family can be deleted. Every object made from the character goes too.
int Neighborhood::DeleteCharacter(Neighbor *neighbor)
{
    if (!neighbor->IsCharacterInline())
        return -1;
    ObjSelector *selector = neighbor->GetSelector();
    int guid = selector->GetGUID();
    ObjectModule *module = GetObjectModule();
    for (Family **it = mFamilies.begin(); it != mFamilies.end(); ++it) {
        if ((*it)->TestMember(guid))
            return -1;
    }
    cXObject *object;
    while ((object = module->GetObjectByGUID(guid)) != 0) {
        s16 id = object->GetID();
        object->mModule->KillObject(id);
        module->GetObjectFromID(id);
    }
    ObjectFolder *folder = GetObjectFolder();
    if (neighbor->IsCharacterInline())
        folder->RemoveSelector(selector);
    RemoveNeighbor(neighbor);
    return 0;
}

// 0x205928. Counts the neighbours in other families who are friends with at least one member.
void Neighborhood::UpdateFamilyFriendsCount(Family *family)
{
    int count = 0;
    for (Neighbor **it = mNeighbors.begin(); it != mNeighbors.end(); ++it) {
        Neighbor *neighbor = *it;
        if (neighbor && !family->TestMember(neighbor->field_0x8) && neighbor->GetNeighborPersonData(0x28)) {
            for (int i = 0; i < family->CountMembers(); i++) {
                Neighbor *member = FindNeighborByGUIDInline(family->GetIndexedMember(i)->GetGUID());
                if (!member)
                    continue;
                // Wii: RelCountsAsRel(level, 6), a friend or closer.
                int level = member->CalculateRelationshipLevel(neighbor);
                if (level >= 6 && level <= 9) {
                    count++;
                    break;
                }
            }
        }
    }
    family->SetFriendCount(count);
}

// 0x206608. Person data 0xD: 0 for somebody who lives here, and at least 1 for a visitor.
void Neighborhood::UpdateInstanceVisitorTypes()
{
    int count = GetObjectModule()->GetNumPeople();
    House *house = GetHouse();
    for (int i = 0; i < count; i++) {
        cXPerson *person = GetObjectModule()->GetPeople(i);
        int type = person->GetPersonData(0xd);
        if (type == 0)
            type = 1;
        if (house->IsResident(person))
            type = 0;
        person->SetPersonData(0xd, type);
    }
}

// 0x2516E8
ObjSelector *Neighborhood::GetNeighborSelector(int id)
{
    Neighbor *neighbor = FindNeighborByIDInline(id);
    if (neighbor)
        return neighbor->GetSelector();
    return 0;
}

// 0x251738
s16 Neighborhood::GetNextNeighborID(s16 id)
{
    while ((unsigned int)id < mNeighbors.size()) {
        id++;
        if (mNeighbors[id - 1])
            return id;
    }
    return 0;
}

// 0x2517A8
// Nothing if the number is taken.
Family *Neighborhood::MakeNewFreePlayFamilyOutOfLine(int number)
{
    if (GetFamilyInline(number))
        return 0;
    return MakeNewFamily(true, number);
}

Family *Neighborhood::GetFamily(int number)
{
    for (Family **it = mFamilies.begin(); it != mFamilies.end(); ++it) {
        if ((*it)->GetNumber() == number)
            return *it;
    }
    return 0;
}

// 0x251828
Family *Neighborhood::GetFamilyInHouse(int house)
{
    for (Family **it = mFamilies.begin(); it != mFamilies.end(); ++it) {
        if ((*it)->GetHouseNumber() == house)
            return *it;
    }
    return 0;
}

// 0x251980
int Neighborhood::AddNewCharacter(Neighbor **result, bool a)
{
    Neighbor *neighbor = AddNewNeighbor(GetObjectFolder()->CreateNewUserSelector(a));
    if (!neighbor)
        return -1;
    neighbor->InitDefaultValues();
    *result = neighbor;
    return 0;
}

// Not matched: 5 of 6 words. The game puts variable 12 in LO and uses madd; every spelling tried
// (ten: either order, named halves, +=, int, long, unsigned, a pointer to the array, a minus)
// gives mult and addu. TryGenericSimCall has the same madd.
#ifdef NON_MATCHING
int Neighborhood::GetTotalAspirationPoints() const
{
    return mVars[13] * 10000 + mVars[12];
}
#endif

// 0x251B28
int Neighborhood::MoveIn(Family *family, int house, bool justMovedIn)
{
    if (house < 1 || house > (int)NghResFile::GetNumHouses())
        return -1;
    family->SetHouseNumber(house);
    family->SetJustMovedIn(justMovedIn);
    family->SetHasFinishedCaf(true);
    return 0;
}

// 0x251DF0. Orders lots by how near they are to the one being played.
bool Neighborhood::compareHouses(const int &a, const int &b)
{
    Neighborhood *hood = GetNeighborhood();
    int x, y, ax, ay, bx, by;
    hood->GetLotPosition(hood->mCurrentHouse, &x, &y);
    hood->GetLotPosition(a, &ax, &ay);
    hood->GetLotPosition(b, &bx, &by);
    int da = (ax - x) * (ax - x) + (ay - y) * (ay - y);
    int db = (bx - x) * (bx - x) + (by - y) * (by - y);
    return da < db;
}

// Wii: fLotPos, x and y of each lot on the map; the first row is unused.
extern int fLotPos[][2]; // 0x510808

// 0x251EB8
void Neighborhood::GetLotPosition(int lot, int *x, int *y)
{
    if (lot < 1 || (unsigned int)lot > 9) {
        *y = 0;
        *x = 0;
        return;
    }
    *x = fLotPos[lot][0];
    *y = fLotPos[lot][1];
}

// 0x251EF8
bool Neighborhood::GetEventFlag(int index)
{
    if (index < 1)
        return mEventFlags[index];
    if (index < 2)
        return mMoreEventFlags[index - 1];
    return false;
}

// 0x251F38
// BUG: flag 1 is set in the first word, as flag 0, but read from the second.
void Neighborhood::SetEventFlag(int index, bool value)
{
    if (index < 1)
        mEventFlags.setFlag(index, value);
    else if (index < 2)
        mEventFlags.setFlag(index - 1, value);
}

SimCache *Neighborhood::GetSimCache()
{
    return (SimCache *)mSimCache;
}

int Neighborhood::GetHouseNumber()
{
    return mCurrentHouse;
}
