#include "game/simulator/core/PassiveInfluenceSystem.h"

#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/PassiveInfluenceMap.h"
#include "game/simulator/core2/PassiveInfluenceTarget.h"

// Wii's name. Counts down what was applied to each target, then checks the map for more. A target
// whose tree moves it or takes it out of the world ends the pass, and one whose tree failed goes.
int PassiveInfluenceSystem::CheckObjects(int ticks)
{
    typedef eastl::list<PassiveInfluenceTarget *, eastl::allocator> Targets;
    typedef eastl::list<eastl::pair<cXObject *, int>, eastl::allocator> Applied;

    if (!PassiveInfluenceMap::s_passiveInfluenceMap)
        return 0;
    Targets::iterator it = mTargets.begin();
    while (it != mTargets.end()) {
        for (Applied::iterator applied = (*it)->mApplied.begin(); applied != (*it)->mApplied.end();) {
            (*applied).second -= ticks;
            if ((*applied).second <= 0) {
                Applied::iterator old = applied;
                applied++;
                (*it)->mApplied.erase(old);
            } else {
                applied++;
            }
        }
        cXObject *object = (*it)->mObject;
        FTilePt location = object->GetLocationRef();
        if (!PassiveInfluenceMap::s_passiveInfluenceMap->CheckObjectInfluence(*it)) {
            if (!object->IsInWorldOutOfLine() || object->GetLocationRef() != location)
                return 1;
            Targets::iterator old = it;
            it++;
            PassiveInfluenceTarget *target = *old;
            mTargets.erase(old);
            delete target;
            return 1;
        }
        if (!object->IsInWorldOutOfLine() || object->GetLocationRef() != location)
            return 1;
        it++;
    }
    return 1;
}
