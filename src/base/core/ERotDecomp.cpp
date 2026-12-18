#include "base/core/ERotDecomp.h"
#include "base/core/engine/dependencies/EAHeap.h"

extern ProtectedAllocPool g_poolRotAnimDecompObjects; // 0x5311D8 (Wii name)

static inline void *AllocLocked(ProtectedAllocPool *pool)
{
    EMutexLock lock(&pool->mMutex);
    return pool->Alloc();
}

// A derived class's bigger object, or one more than the pool holds, comes from the main heap.
void *ERotDecomp::operator new(unsigned int size)
{
    if (size == sizeof(ERotDecomp)) {
        void *block = AllocLocked(&g_poolRotAnimDecompObjects);
        if (block)
            return block;
    }
    return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
}

void ERotDecomp::operator delete(void *block)
{
    if (g_poolRotAnimDecompObjects.Contains(block)) {
        EMutexLock lock(&g_poolRotAnimDecompObjects.mMutex);
        g_poolRotAnimDecompObjects.Free(block);
    } else {
        MainHeap()->Free(block);
    }
}

static inline ERotKeyframe *FindCached(ERotDecomp *decomp, int frame)
{
    for (int i = 0; i < 4; i++) {
        if (decomp->mCache[i].frame == frame)
            return &decomp->mCache[i].key;
    }
    return 0;
}

ERotKeyframe *ERotDecomp::GetCachedKeyFrame(int frame)
{
    for (int i = 0; i < 4; i++) {
        if (mCache[i].frame == frame)
            return &mCache[i].key;
    }
    return 0;
}

void ERotDecomp::CacheKeyFrame(const ERotKeyframe &key, int frame)
{
    if (!FindCached(this, frame)) {
        mCacheIndex = (mCacheIndex + 1) % 4;
        mCache[mCacheIndex].frame = frame;
        mCache[mCacheIndex].key = key;
    }
}

void *ERotDecomp1Dof::operator new(unsigned int size)
{
    return MainHeap()->MallocWrapper(size, 0);
}

void ERotDecomp1Dof::operator delete(void *block)
{
    MainHeap()->Free(block);
}
