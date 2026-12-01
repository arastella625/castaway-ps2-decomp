#include "game/simulator/core2/FamilyImpl.h"

s32 FamilyImpl::GetNumber()
{
    return field_0x8;
}

void FamilyImpl::SetNumber(int value)
{
    field_0x8 = value;
}

s32 FamilyImpl::GetHouseNumber()
{
    return field_0xc;
}

void FamilyImpl::SetHouseNumber(int value)
{
    field_0xc = value;
}

s32 FamilyImpl::GetCreationOrder()
{
    return field_0x10;
}

void FamilyImpl::SetCreationOrder(int value)
{
    field_0x10 = value;
}

int FamilyImpl::GetFunds()
{
    return field_0x14;
}

u32 FamilyImpl::GetPetPoints()
{
    return field_0x18;
}

s32 FamilyImpl::GetHouseValue()
{
    return field_0x1c;
}

void FamilyImpl::SetHouseValue(int value)
{
    field_0x1c = value;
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
    return (InventoryItems *)mInventory;
}
