// A core file: Commander's constructor is inlined.
#define COMMANDER_INLINE inline
#include "game/simulator/core/ObjectModule.h"

#include "common/StringFunctions.h"

#include "game/simulator/core/cXObject.h"

ObjectModule::ObjectModule()
    : mInitialized(0), mRelationsDirty(0), mSimFlags(eastl::allocator()), mFirst(0), field_0x2c(0),
      mModeBlockers(eastl::allocator()), mKillQueue(eastl::allocator()), mPeople(eastl::allocator()),
      mPortals(eastl::allocator()), mGlobalRoutingSlots(eastl::allocator()), mTutorialObject(0),
      mDeletingAll(0), mObjects(eastl::allocator()), mKillingAll(0)
{
    memset(mSpecialObjects, 0, sizeof(mSpecialObjects));
}
