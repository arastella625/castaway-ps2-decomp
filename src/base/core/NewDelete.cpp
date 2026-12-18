#include "base/core/EMutexInline.h"
#include "base/core/engine/dependencies/EAHeap.h"

// The global operators: the protected pools for small blocks, then the main heap. The bodies
// are EAHeap's, inlined here (EAHeap.cpp keeps the out-of-line copies).

// Flags bit 4 keeps an allocation out of the protected pools.
#define EAHEAP_NO_POOL 0x10

inline void *EAHeap::MallocWrapper(u32 size, int flags)
{
    if (!size)
        return 0;
    if (!(flags & EAHEAP_NO_POOL)) {
        void *block = s_protectedPoolManager->AttemptPoolAlloc(size, 8);
        if (block)
            return block;
    }
    return Malloc(size, flags);
}

inline void *EAHeap::MallocAlignedWrapper(u32 size, u32 alignment, u32 offset, int flags)
{
    u32 rounded = (size + alignment - 1) & -alignment;
    if (!rounded)
        return 0;
    if (alignment <= 8) {
        if (!(flags & EAHEAP_NO_POOL)) {
            void *block = s_protectedPoolManager->AttemptPoolAlloc(rounded, 8);
            if (block)
                return block;
        }
        return Malloc(rounded, flags);
    }
    if (!(flags & EAHEAP_NO_POOL)) {
        void *block = s_protectedPoolManager->AttemptPoolAlloc(rounded, alignment);
        if (block)
            return block;
    }
    return MallocAligned(rounded, alignment, offset, flags);
}

inline void EAHeap::Free(void *block)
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

void *operator new(unsigned int size)
{
    return MainHeap()->MallocWrapper(size, 0);
}

void *operator new[](unsigned int size)
{
    return MainHeap()->MallocWrapper(size, 0);
}

void operator delete(void *block)
{
    MainHeap()->Free(block);
}

void operator delete[](void *block)
{
    MainHeap()->Free(block);
}

// The two forms EASTL's allocator calls; the names, the debug flags and the place are dropped.
void *operator new[](unsigned int size, const char *name, int flags, unsigned int debugFlags,
                     const char *file, int line)
{
    return MainHeap()->MallocWrapper(size, flags);
}

void *operator new[](unsigned int size, unsigned int alignment, unsigned int offset, const char *name,
                     int flags, unsigned int debugFlags, const char *file, int line)
{
    return MainHeap()->MallocAlignedWrapper(size, alignment, offset, flags);
}
