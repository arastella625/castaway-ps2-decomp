// The game calls the map iterators' constructors here.
#define EASTL_TREE_ITERATOR_OUT_OF_LINE
#include "game/simulator/core2/HitMan.h"

// EASTL's map::erase, which only hands its range on; inlined on PS2.
static inline cHitMan::ControlGroupMap::iterator EraseRange(cHitMan::ControlGroupMap &map,
    cHitMan::ControlGroupMap::iterator first, cHitMan::ControlGroupMap::iterator last)
{
    return map.erase(first, last);
}

// Wii: ControlGroup, the group by number, made when it isn't there yet.
cHitControlGroup *cHitMan::ControlGroup(int id)
{
    ControlGroupMap::iterator it = mControlGroups.find(id);
    cHitControlGroup *group;
    if (it == mControlGroups.end()) {
        group = new cHitControlGroup(id);
        mControlGroups[id] = group;
    } else {
        group = (*it).second;
    }
    return group;
}

// Every track is killed and every control group deleted.
int cHitMan::Shutdown()
{
    GetSoundCache()->KillAll();
    GetSoundCache()->Shutdown();
    ControlGroupMap::iterator first = mControlGroups.begin();
    ControlGroupMap::iterator last = mControlGroups.end();
    for (ControlGroupMap::iterator it = first; it != last; it++) {
        cHitControlGroup *group = (*it).second;
        if (group)
            delete group;
    }
    EraseRange(mControlGroups, first, last);
    mTimer.Shutdown();
    return 1;
}
