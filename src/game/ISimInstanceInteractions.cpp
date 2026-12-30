#include "game/ISimInstance.h"
#include "common/EGlobal.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/InteractionList.h"

extern u32 _framecount;
extern "C" int rand();
class cXPerson;
void CollectInteractionsForObject(cXObject *object, InteractionList &list, cXPerson *person, int a,
                                  bool b); // 0x32B770

// ObjectUtils.cpp has the function; this caller inlines it.
inline void CollectForSelected(cXObject *object, InteractionList &list, int a)
{
    if (object) {
        cXPerson *person = _globals.mPlayerPerson;
        if (person)
            CollectInteractionsForObject(object, list, person, a, false);
    }
}

// The answer is kept for 10 to 25 frames, and while the simulator is stalled.
bool ISimInstance::HasInteractions()
{
    bool has;
    cXObject *object = mObject;
    if (GetSimulator()->field_0xd4 != 0 || // Wii: IsStalled
        mInteractionsFrame > (int)_framecount) {
        has = mHasInteractions;
    } else {
        InteractionList list;
        list.clear();
        if (!object->GetData(0x22))
            CollectForSelected(object, list, 1);
        has = list.size() != 0;
        mHasInteractions = has;
        int wait = (rand() & 0xf) + 10;
        mInteractionsFrame = _framecount + wait;
    }
    return has;
}
