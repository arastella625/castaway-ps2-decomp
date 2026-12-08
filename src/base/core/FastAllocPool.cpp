#include "base/core/FastAllocPool.h"

// Wii: the name is not kept.
FastAllocPool::FastAllocPool(char *name, void *block, int size, int count)
{
    mBlock = 0;
    mFree = 0;
    mCount = 0;
    mSize = 0;
    mAlign = 0;
    if (block && size && count) {
        Init(block, size, count);
    }
}

FastAllocPool::~FastAllocPool()
{
}

#ifdef NON_MATCHING
// 10 of 35 words differ, all register choice: the game copies block and size into t0 and t1
// at the top and reuses a1 and a2 for the end pointer and the 'EERF' constant; this build keeps
// the parameters in place and needs two more words. Tried: the loop over the parameter, a
// char * or u32 * local, the local declared first or last, local copies of both parameters,
// a while loop, the count compared unsigned or signed. The logic is the Wii's.
void FastAllocPool::Init(void *block, int size, int count)
{
    mBlock = block;
    mCount = count;
    mSize = size;
    u32 bits = size | ((u32)block & 0xFFFFFF);
    mAlign = bits & -bits;
    mEnd = (char *)block + size * count - 1;
    mFree = 0;
    char *p = (char *)block;
    for (u32 i = 0; i < (u32)mCount; i++) {
        if (p) {
            ((u32 *)p)[0] = 0x45455246;
            ((void **)p)[1] = mFree;
            mFree = p;
        }
        p += size;
    }
}
#endif
