#include "game/simulator/core2/PlayerFamilyImpl.h"

bool PlayerFamilyImpl::ShouldSerializeMotives()
{
    return true;
}

PlayerFamilyImpl::PlayerFamilyImpl(int number) : FamilyImpl(number)
{
}

PlayerFamilyImpl::PlayerFamilyImpl(FamilyImpl *other) : FamilyImpl(other)
{
}

#include "common/ReconBuffer.h"
#include "common/eastl.h"

// The player family's resources are stored with 0x4000 set in the ID.
int PlayerFamilyImpl::GetResfileStorageId(s16 id)
{
    return id | 0x4000;
}

int PlayerFamilyImpl::GetStatValue(int index) const
{
    if ((u32)index >= 25)
        return 0;
    return mStats[index];
}

int PlayerFamilyImpl::SetStatValue(int index, s16 value)
{
    if ((u32)index >= 25)
        return 0;
    mStats[index] = value;
    return 1;
}

int PlayerFamilyImpl::GetStatRef(int index, const s16 **ref)
{
    if (ref == 0)
        return 0;
    if ((u32)index >= 25) {
        *ref = 0;
        return 0;
    }
    *ref = &mStats[index];
    return 1;
}

void PlayerFamilyImpl::ClearFamily()
{
    FamilyImpl::ClearFamily();
    memset(mStats, 0, sizeof(mStats));
}

void PlayerFamilyImpl::DoStream(ReconBuffer *buffer, int a)
{
    FamilyImpl::DoStream(buffer, a);
    buffer->Recon16(mStats, 25);
}

PlayerFamilyImpl::~PlayerFamilyImpl()
{
}
