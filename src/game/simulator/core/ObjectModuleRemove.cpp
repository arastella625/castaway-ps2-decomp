#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/cXPerson.h"

// Takes an object out of the module's tables: by ID, the linked list, the kill queue, the
// people or portals, and what blocks buy and build mode.
void ObjectModule::RemoveObject(cXObject *object)
{
    s16 id = object->mID;
    if (mObjects[id - 1] != object)
        return;
    mObjects[id - 1] = 0;
    cXObject *previous = 0;
    for (cXObject *i = mFirst; i; i = i->mNext) {
        if (i == object) {
            if (previous)
                previous->mNext = object->mNext;
            if (object == mFirst)
                mFirst = object->mNext;
            if (object == mLast)
                mLast = previous;
            break;
        }
        previous = i;
    }
    for (s16 *it = mKillQueue.begin(); it != mKillQueue.end();) {
        if (*it == id)
            it = mKillQueue.erase(it);
        else
            ++it;
    }
    cXPerson *person = object->GetPerson();
    if (person) {
        for (cXPerson **it = mPeople.begin(); it != mPeople.end(); ++it) {
            if (*it == person) {
                do {
                    mPeople.erase(it);
                } while (0);
                break;
            }
        }
    }
    cXPortal *portal = object->GetPortal();
    if (portal) {
        for (cXPortal **it = mPortals.begin(); it != mPortals.end(); ++it) {
            if (*it == portal) {
                do {
                    mPortals.erase(it);
                } while (0);
                break;
            }
        }
    }
    bool removed;
    do {
        removed = false;
        for (cXObject **it = mModeBlockers.begin(); it != mModeBlockers.end(); ++it) {
            if (*it == object) {
                EnableBuyAndBuild(object);
                removed = true;
                break;
            }
        }
    } while (removed);
}
