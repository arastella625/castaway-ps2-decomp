#include "game/simulator/core2/FamilyImpl.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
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