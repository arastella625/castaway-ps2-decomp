#include "base/core/engine/dependencies/EAHeap.h"
#include "base/core/EThreadMutex.h"

FPHeap::FPHeap(const char *name, void *core, u32 size, EAHeap *nextHeap, EAHeap *nextHeap2)
{
    mHeapName = name;
    mNextHeap = nextHeap;
    mNextHeap2 = nextHeap2;
    Clear();
    mHeapID = s_nNextHeapID++;
    Init(core, size);
    SetAllocatorName(mHeapName);
}

void *FPHeap::Malloc(u32 size, int flags)
{
    if (!size)
        return 0;
    void *block = s_protectedPoolManager->AttemptPoolAlloc(size, 8);
    if (block)
        return block;
    block = GeneralAllocator::Malloc(size, flags);
    if (block)
        return block;
    if (mNextHeap)
        block = mNextHeap->Malloc(size, flags);
    if (block)
        return block;
    if (mNextHeap2)
        block = mNextHeap2->Malloc(size, flags);
    if (block)
        return block;
    WarnHeapFull(size);
    return 0;
}

void FPHeap::Free(void *block)
{
    if (block) {
        ProtectedAllocPool *pool = s_protectedPoolManager->FindPoolForBlock(block);
        if (pool) {
            EMutexLock lock(&pool->mMutex);
            pool->Free(block);
        } else {
            EAHeap *heap = FindHeapForAddress(block);
            if (heap)
                heap->GeneralAllocator::Free(block);
        }
    }
}
