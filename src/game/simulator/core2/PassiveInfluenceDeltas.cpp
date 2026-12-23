#include "game/simulator/core/PassiveInfluenceSystem.h"

#include "game/simulator/core2/PassiveInfluenceMovable.h"
#include "game/simulator/core2/PassiveInfluencePerson.h"

// The last system made stays the one in use.
PassiveInfluenceSystem::PassiveInfluenceSystem()
    : mPeople(eastl::allocator()), mObjects(eastl::allocator()), mTargets(eastl::allocator()),
      mMovables(eastl::allocator()), mPortals(eastl::allocator())
{
    if (s_passiveInfluenceSystem == 0)
        s_passiveInfluenceSystem = this;
}

#ifdef NON_MATCHING
// All 94 words match when this returns int, 1 where it adds and 0 at the end, as the game's does.
// Its one caller, cXObject::TrySetMotiveDelta, matches only with a void declaration: any return
// type moves its `li v0, 1` two words down. Tried in the caller with int, long, bool, s16, s8 and
// u8 returns: the type as int, u8, a ternary and an argument, the system in a local, the result
// tested, stored and cast away, and the call in a do block.
// Only a Sim or a moving object keeps motives; both lists are searched for the object.
void PassiveInfluenceSystem::SetInfluenceMotiveDelta(cXObject *object, u8 motive, f32 delta, s16 limit, s8 type)
{
    TypedMotiveInc inc(motive, delta, limit, type);
    eastl::list<PassiveInfluencePerson *, eastl::allocator>::iterator person;
    for (person = mPeople.begin(); person != mPeople.end(); person++) {
        if ((*person)->mObject == object)
            break;
    }
    if (person != mPeople.end()) {
        (*person)->mMotives.push_back(inc);
        return;
    }
    eastl::list<PassiveInfluenceMovable *, eastl::allocator>::iterator movable;
    for (movable = mMovables.begin(); movable != mMovables.end(); movable++) {
        if ((*movable)->mObject == object)
            break;
    }
    if (movable != mMovables.end()) {
        (*movable)->mMotives.push_back(inc);
        return;
    }
}
#endif

void PassiveInfluenceSystem::ClearInfluenceMotiveDeltas(cXObject *object)
{
    eastl::list<PassiveInfluencePerson *, eastl::allocator>::iterator person;
    for (person = mPeople.begin(); person != mPeople.end(); person++) {
        if ((*person)->mObject == object)
            break;
    }
    if (person != mPeople.end()) {
        (*person)->mMotives.clear();
        return;
    }
    eastl::list<PassiveInfluenceMovable *, eastl::allocator>::iterator movable;
    for (movable = mMovables.begin(); movable != mMovables.end(); movable++) {
        if ((*movable)->mObject == object)
            break;
    }
    if (movable != mMovables.end())
        (*movable)->mMotives.clear();
}
