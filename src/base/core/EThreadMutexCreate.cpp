#include "base/core/EMutexInline.h"

// In a file of its own because EMutex's constructor is inlined here, twice.
EThreadMutex::EThreadMutex()
{
    mOwner = 0;
    mCount = 0;
}
