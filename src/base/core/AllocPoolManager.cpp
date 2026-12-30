#include "base/core/engine/dependencies/EAHeap.h"

#ifdef NON_MATCHING
// 15 of 60 words differ, all from the loop's three counters: the game advances the pool pointer
// and the mutex pointer, and reads mAlign off the pool; this build reads it off the mutex
// (-8), and so ranks the three registers differently. Tried: a pool pointer or reference, the
// locked allocation as an inline on the pool, a while loop, `continue`, the pool stepped by
// hand, a local for the array.
// Tries the pool for the size, then each larger one whose blocks are aligned well enough.
template <>
void *AllocPoolManager<ProtectedAllocPool>::AttemptPoolAlloc(unsigned int size, unsigned int alignment)
{
    if (size > 128)
        return 0;
    for (int i = (size - 1) >> 3; i < 16; i++) {
        if (mPools[i].mAlign >= alignment) {
            void *block;
            {
                EMutexLock lock(&mPools[i].mMutex);
                block = mPools[i].Alloc();
            }
            if (block)
                return block;
        }
    }
    return 0;
}
#endif

template <>
ProtectedAllocPool *AllocPoolManager<ProtectedAllocPool>::FindPoolForBlock(void *block)
{
    if (block < mLow || block >= mHigh)
        return 0;
    int low = 0;
    int high = 15;
    while (low <= high) {
        int middle = (high - low) / 2 + low;
        int index = mOrder[middle];
        if (mPools[index].IsBelow(block))
            low = middle + 1;
        else if (mPools[index].IsAbove(block))
            high = middle - 1;
        else
            return &mPools[index];
    }
    return 0;
}
