// The game calls the map iterators' constructors here.
#define EASTL_TREE_ITERATOR_OUT_OF_LINE
#include "game/simulator/core2/HitMan.h"

extern int s_activeDuckPri; // 0x4922F0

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
    mControlGroups.erase(first, last);
    mTimer.Shutdown();
    return 1;
}

// No track ducks the others any more.
void cHitMan::DuckMapRemoveAll()
{
    mDuckMap.erase(mDuckMap.begin(), mDuckMap.end());
    s_activeDuckPri = 0;
    UpdateActiveTrackVolumes();
}

// The highest priority of any track, 0 for none.
int cHitMan::DuckMapMaxPri()
{
    int highest = 0;
    DuckMap::iterator last = mDuckMap.end();
    for (DuckMap::iterator it = mDuckMap.begin(); it != last; it++) {
        int priority = (*it).second;
        if (priority > highest)
            highest = priority;
    }
    return highest;
}

// A priority of 0 takes the track out.
void cHitMan::DuckMapSetSndobPri(cTrack *track, int priority)
{
    if (priority) {
        mDuckMap[track] = priority;
    } else {
        mDuckMap.erase(track);
    }
    s_activeDuckPri = DuckMapMaxPri();
    UpdateActiveTrackVolumes();
}
