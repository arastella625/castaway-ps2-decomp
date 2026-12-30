#include "game/simulator/core/ObjectIterator.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXObject.h"

void ObjectIterator::init(const CTilePt &tile, IterateType type)
{
    s16 id = GetObjectModule()->GetTileObjectID(tile);
    mObject = mStart = GetObjectModule()->GetObjectFromID(id);
    mType = type;
}

// 0x254CA8
ObjectIterator::ObjectIterator(cXObject *object, IterateType type)
{
    mStart = object;
    mObject = object;
    mType = type;
}

#ifdef NON_MATCHING
// Wii's names, both inlined on PS2.
static inline int HierCountSlots(cXObject *object) { return object->mObjectSlots.size(); }
static inline cXObject *HierGetChild(cXObject *object, int slot)
{
    return object->mModule->GetObjectFromID(object->mObjectSlots[slot].mObjectID);
}

// 63 of 64 words line up: after the first count test the game branches past the loop's own copy
// of it, and this runs the copy (a nop where the branch is). Tried: while and for with a break,
// do with the test at the top or bottom, continue, goto, and each of those under the outer if;
// without the outer if the registers change too.
// Depth first: the first object in the current one's slots, else the next slot of whatever
// holds it, up to the object the iterator started on.
ObjectIterator &ObjectIterator::operator++()
{
    if (mObject == 0)
        return *this;
    cXObject *object = mObject;
    int slot = 0;
    do {
        int count = HierCountSlots(object);
        if (slot < count) {
            do {
                if (slot >= count)
                    break;
                mObject = HierGetChild(object, slot);
                slot++;
            } while (mObject == 0);
        }
        if (mObject == 0) {
            if (object == mStart)
                return *this;
            HierarchySite site(object);
            object = site.mObject;
            slot = site.mSlot + 1;
        }
    } while (mObject == 0);
    return *this;
}
#endif
