#include "game/simulator/core2/FamilyImpl.h"
#include "common/EGlobal.h"
#include "common/ReconBuffer.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/ReconObject.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/utility/StringBuffer2.h"

s32 FamilyImpl::GetNumber()
{
    return mNumber;
}

void FamilyImpl::SetNumber(int value)
{
    mNumber = value;
}

s32 FamilyImpl::GetHouseNumber()
{
    return mHouseNumber;
}

void FamilyImpl::SetHouseNumber(int value)
{
    mHouseNumber = value;
}

s32 FamilyImpl::GetCreationOrder()
{
    return mCreationOrder;
}

void FamilyImpl::SetCreationOrder(int value)
{
    mCreationOrder = value;
}

int FamilyImpl::GetFunds()
{
    return mFunds;
}

u32 FamilyImpl::GetPetPoints()
{
    return mPetPoints;
}

s32 FamilyImpl::GetHouseValue()
{
    return mHouseValue;
}

void FamilyImpl::SetHouseValue(int value)
{
    mHouseValue = value;
}

int FamilyImpl::GetStatValue(int a) const
{
    return 0;
}

int FamilyImpl::GetStatRef(int a, const s16 * *b)
{
    return 0;
}

bool FamilyImpl::ShouldSerializeMotives()
{
    return false;
}

int FamilyImpl::MyDoCommand(s16 a, int b)
{
    return 0;
}

void FamilyImpl::SetFriendCount(int count)
{
    mFriendCount = count;
    mFriendCountDirty = 0;
}

void FamilyImpl::SetFriendCountDirty(bool dirty)
{
    mFriendCountDirty = dirty;
}

int FamilyImpl::GetHasPhone()
{
    return mFlags & 1;
}

void FamilyImpl::SetHasPhone(bool a)
{
    mFlags &= ~1;
    if (a) {
        mFlags |= 1;
    }
}

int FamilyImpl::GetHasBaby()
{
    return (mFlags >> 1) & 1;
}

void FamilyImpl::SetHasBaby(bool a)
{
    mFlags &= ~2;
    if (a) {
        mFlags |= 2;
    }
}

int FamilyImpl::GetJustMovedIn()
{
    return (mFlags >> 2) & 1;
}

void FamilyImpl::SetJustMovedIn(bool a)
{
    mFlags &= ~4;
    if (a) {
        mFlags |= 4;
    }
}

int FamilyImpl::GetIsFreeplay()
{
    return (mFlags >> 3) & 1;
}

void FamilyImpl::SetIsFreeplay(bool a)
{
    mFlags &= ~8;
    if (a) {
        mFlags |= 8;
    }
}

int FamilyImpl::GetHasFinishedCaf()
{
    return (mFlags >> 4) & 1;
}

void FamilyImpl::SetHasFinishedCaf(bool a)
{
    mFlags &= ~16;
    if (a) {
        mFlags |= 16;
    }
}

InventoryItems *FamilyImpl::GetInventory()
{
    return &mInventory;
}

int FamilyImpl::GetResfileStorageId(s16 id)
{
    return id;
}

int FamilyImpl::CountMembers()
{
    return mMembers.size();
}

FamilyMember *FamilyImpl::GetIndexedMember(int index)
{
    if (index < 0 || index >= (int)mMembers.size())
        return 0;
    return &mMembers[index];
}

FamilyMember *FamilyImpl::GetMemberByGUID(int guid)
{
    for (FamilyMember *it = mMembers.begin(); it != mMembers.end(); it++) {
        if (it->mGUID == guid)
            return it;
    }
    return 0;
}

int FamilyImpl::TestMember(const cXPerson *person) const
{
    int guid = person->mSelector->GetGUID();
    return TestMember(guid);
}

int FamilyImpl::TestMember(int guid) const
{
    for (const FamilyMember *it = mMembers.mpBegin; it != mMembers.mpEnd; it++) {
        if (it->mGUID == guid)
            return 1;
    }
    return 0;
}

void FamilyImpl::GetName(StringBuffer2 *name)
{
    name->copy(mName.c_str());
}

void FamilyImpl::SetName(const StringBuffer2 *name)
{
    mName.assign(name->c_str());
}

// Funds and pet points are capped at 999999.
void FamilyImpl::SetFunds(int value)
{
    if (value <= 999999)
        mFunds = value;
    else
        mFunds = 999999;
}

void FamilyImpl::SetPetPoints(int value)
{
    if (value <= 999999)
        mPetPoints = value;
    else
        mPetPoints = 999999;
}

int FamilyImpl::GetNetWorth()
{
    return GetNeighborhood()->GetFamilyNetWorth(this);
}

int FamilyImpl::GetFriendCount()
{
    return GetNeighborhood()->GetFamilyFriendsCount(this);
}

// The name, "_" and the family number.
void FamilyImpl::GetExportName(StringBuffer2 *name)
{
    static const u16 separator[] = {'_', 0};
    GetName(name);
    name->append(separator, -1);
    name->appendNum(mNumber);
}
FamilyImpl::~FamilyImpl()
{
}

// Puts every member's Sim on the lot, after taking off any already there.
// NON_MATCHING: 9 of 50 words (dr.ps1): begin and the index offset take v1 and v0 the other way
// round at the loop's top and in the size test at its bottom, and the game's copy is one word
// longer (alignment). mMembers[i] gives 26 words: it reloads begin at the top, where the game
// reuses the bottom's load. Tried: mpBegin[i], begin()[i], mpBegin + i and i + mpBegin, a GUID
// local, a Neighbor local, FamilyMember::GetGUID, i++ inside the index (9 each), an unsigned
// index and mpEnd - mpBegin in the test (26 and 42).
#ifdef NON_MATCHING
void FamilyImpl::CreateFamilyInLot()
{
    RemoveFamilyFromLot();
    ObjectModule *module = GetObjectModule();
    for (int i = 0; i < (int)mMembers.size(); i++) {
        module->CreateNeighbor(GetNeighborhood()->FindNeighborByGUID(mMembers.mpBegin[i].mGUID));
    }
}
#endif

void FamilyImpl::RemoveFamilyFromLot()
{
    ObjectModule *module = GetObjectModule();
    for (int i = 0; i < (int)mMembers.size(); i++) {
        Neighbor *neighbor = GetNeighborhood()->FindNeighborByGUID(mMembers[i].mGUID);
        cXPerson *person = module->GetPersonByGUID(neighbor->GetGUID());
        if (person)
            module->KillObject(person->GetID());
    }
}

void FamilyImpl::AddMember(int guid)
{
    for (FamilyMember *it = mMembers.begin(); it != mMembers.end(); it++) {
        if (it->mGUID == guid)
            return;
    }
    mMembers.push_back(FamilyMember(guid));
}

void FamilyImpl::RemoveMember(int guid)
{
    for (FamilyMember *it = mMembers.begin(); it != mMembers.end(); it++) {
        if (it->mGUID == guid) {
            mMembers.erase(it);
            return;
        }
    }
}

// Removing a member shifts the rest, so the search starts again after each one.
void FamilyImpl::RemoveAllMembers()
{
restart:
    int count = CountMembers();
    for (int i = 0; i < count; i++) {
        FamilyMember *member = GetIndexedMember(i);
        if (member) {
            RemoveMember(member->mGUID);
            goto restart;
        }
    }
}

// A negative ID clears the family.
FamilyImpl::FamilyImpl(int number) : mNumber(number), mMembers(eastl::allocator())
{
    mInventory.SetFamily(this);
    mHouseNumber = 0;
    mCreationOrder = -1;
    mFunds = 0;
    mPetPoints = 0;
    mHouseValue = 0;
    mFriendCount = 0;
    mName.erase(0, (unsigned int)-1);
    mFriendCountDirty = 1;
    mFlags = 0;
}

void FamilyImpl::ClearFamily()
{
    SetHouseNumber(0);
    mFunds = 0;
    mPetPoints = 0;
    mHouseValue = 0;
    mFriendCount = 0;
}

int FamilyImpl::LoadFamily(iResFile *file, int id)
{
    if (id >= 0) {
        mNumber = id;
        int a = 0;
        return LoadByResID(file, GetResfileStorageId(id), &a);
    }
    mNumber = -1;
    mName.erase(0, -1);
    return 0;
}

// Stored as resource type 'FAMI'.
int FamilyImpl::SaveFamily(iResFile *file, int a)
{
    if (mNumber == -1)
        return 0;
    return ReconSaveObject(this, file, 0x46414D49, GetResfileStorageId(mNumber), a) == 0;
}

// The ID of the first member whose Sim is on the lot, or 0.
s16 FamilyImpl::FindInstancedFamilyMember()
{
    int count = CountMembers();
    for (int i = 0; i < count; i++) {
        int guid = GetIndexedMember(i)->mGUID;
        cXObject *object = GetObjectModule()->GetObjectByGUID(guid);
        if (object)
            return object->GetID();
    }
    return 0;
}

// The members go first: the vector is swapped for an empty one.
int FamilyImpl::LoadByResID(iResFile *file, int id, int *a)
{
    s16 resource = id;
    do {
        typedef eastl::vector<FamilyMember, eastl::allocator> Members;
        Members empty = Members(eastl::allocator());
        empty.swap(mMembers);
    } while (0);
    return ReconLoadObject(this, file, 0x46414D49, resource, a) == 0;
}

FamilyImpl::FamilyImpl(FamilyImpl *other)
    : mNumber(other->mNumber), mHouseNumber(other->mHouseNumber), mCreationOrder(other->mCreationOrder),
      mFunds(other->mFunds), mPetPoints(other->mPetPoints), mHouseValue(other->mHouseValue),
      mFriendCount(other->mFriendCount), mFriendCountDirty(1), mMembers(other->mMembers),
      mFlags(other->mFlags)
{
    mName = other->mName;
    mInventory.SetFamily(this);
}

void FamilyImpl::DoStream(ReconBuffer *buffer, int version)
{
    buffer->ReconInt(&mHouseNumber, 1);
    buffer->ReconInt(&mCreationOrder, 1);
    SetFunds(mFunds);
    buffer->ReconInt(&mFunds, 1);
    if (version >= 0x66) {
        SetPetPoints(mPetPoints);
        buffer->ReconInt(&mPetPoints, 1);
    }
    buffer->ReconInt(&mHouseValue, 1);
    buffer->ReconInt(&mFriendCount, 1);
    buffer->ReconInt(&mFlags, 1);
    DoContainerStream(mMembers, mMembers.begin(), buffer, version);
    buffer->ReconString(mName);
    if (buffer->IsReading())
        Globs::pEORGlobals->GetNghFamilyName(mName);
    if (version >= 0x66)
        mInventory.DoStream(buffer, version);
    mInventory.SetFamily(this);
    if (version < 0x73)
        SetHasFinishedCaf(true);
}
