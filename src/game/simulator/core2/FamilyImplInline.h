#ifndef GAME_SIMULATOR_CORE2_FAMILYIMPLINLINE_H
#define GAME_SIMULATOR_CORE2_FAMILYIMPLINLINE_H

// FamilyImpl's constructor, which Neighborhood::Load has inlined. FamilyImpl.cpp defines
// FAMILYIMPL_CTOR_INLINE as nothing first, for the copy at 0x2491A8.

#include "game/simulator/core2/FamilyImpl.h"

#ifndef FAMILYIMPL_CTOR_INLINE
#define FAMILYIMPL_CTOR_INLINE inline
#endif

FAMILYIMPL_CTOR_INLINE FamilyImpl::FamilyImpl(int number) : mNumber(number), mMembers(eastl::allocator())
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

#endif
