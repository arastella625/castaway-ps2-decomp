#include "base/core/ESingleLock.h"

bool ESingleLock::Lock(u32 timeout)
{
    mLocked = mObject->Acquire(timeout);
    return mLocked;
}

bool ESingleLock::Unlock()
{
    if (mLocked)
        mLocked = !mObject->Release();
    return !mLocked;
}
