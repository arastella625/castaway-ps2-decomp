#include "base/core/EThreadMutex.h"

// A count of 1 with no other maximum: one holder at a time.
EMutex::EMutex()
{
    mSem.Create(1, -1);
}
