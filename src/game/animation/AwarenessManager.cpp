#include "game/animation/AwarenessManager.h"

// Starts looking at an object, if the Sim isn't aware of one already.
int AwarenessManager::SetAwareOfObject(cXObject *object)
{
    if (mObject == 0 && object) {
        mObject = object;
        field_0x20 = 1;
        mFlags = (mFlags | 0x20) & ~0x800;
        return 1;
    }
    return 0;
}

int AwarenessManager::SetAwareOfObjectKilled(cXObject *object)
{
    if (mObject && mObject == object) {
        mFlags |= 0x800;
        return 1;
    }
    return 0;
}

int AwarenessManager::ClearAwareOfObject(cXObject *object)
{
    if (object == mObject) {
        if (mFlags & 0x20) {
            mObject = 0;
            mTarget = EVec3(0.0f);
            mFlags = (mFlags | 8) & ~0x20;
        }
        return 1;
    }
    return 0;
}
