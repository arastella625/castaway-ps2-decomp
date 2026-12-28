#include "base/core/engine/dependencies/EAHeap.h"
#include "common/eastl.h"

// Flags bit 4 keeps an allocation out of the protected pools.
#define EAHEAP_NO_POOL 0x10

EAHeap::EAHeap(const char *name, void *core, u32 size, EAHeap *nextHeap, EAHeap *nextHeap2)
    : EA::Allocator::GeneralAllocator(0, 0, true, false, 0, 0)
{
    mHeapName = name;
    mNextHeap = nextHeap;
    mNextHeap2 = nextHeap2;
    Clear();
    mHeapID = s_nNextHeapID++;
    Init(core, size);
    SetAllocatorName(mHeapName);
}

bool EAHeap::Init(void *core, u32 size)
{
    if (core && size)
        return GeneralAllocator::Init(core, size, false, false, 0, 0);
    return true;
}

void *EAHeap::MallocWrapper(u32 size, int flags)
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

void *EAHeap::Malloc(u32 size, int flags)
{
    void *block = GeneralAllocator::Malloc(size, flags);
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

// Rounds the size up to the alignment; small alignments go through MallocWrapper's path.
void *EAHeap::MallocAlignedWrapper(u32 size, u32 alignment, u32 offset, int flags)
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

void *EAHeap::MallocAligned(u32 size, u32 alignment, u32 offset, int flags)
{
    void *block = GeneralAllocator::MallocAligned(size, alignment, offset, flags);
    if (block)
        return block;
    if (mNextHeap)
        block = mNextHeap->MallocAligned(size, alignment, offset, flags);
    if (block)
        return block;
    if (mNextHeap2)
        block = mNextHeap2->MallocAligned(size, alignment, offset, flags);
    if (block)
        return block;
    WarnHeapFull(size);
    return 0;
}

void *EAHeap::CallocWrapper(u32 count, u32 size, int flags)
{
    u32 total = count * size;
    if (!total)
        return 0;
    if (!(flags & EAHEAP_NO_POOL)) {
        void *block = s_protectedPoolManager->AttemptPoolAlloc(total, 8);
        if (block) {
            memset(block, 0, total);
            return block;
        }
    }
    return Calloc(count, size, flags);
}

void *EAHeap::Calloc(u32 count, u32 size, int flags)
{
    void *block = GeneralAllocator::Calloc(count, size, flags);
    u32 total = count * size;
    if (block)
        return block;
    if (mNextHeap)
        block = mNextHeap->Calloc(count, size, flags);
    if (block)
        return block;
    if (mNextHeap2)
        block = mNextHeap2->Calloc(count, size, flags);
    if (block)
        return block;
    WarnHeapFull(total);
    return 0;
}

// A block from a protected pool goes back to its pool under the pool's lock; any other goes
// to whichever heap holds its address.
void EAHeap::Free(void *block)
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

void EAHeap::Compact()
{
    PPMMutexAutoLock lock(mMutex);
    if (mFastBinFlags & 1)
        ClearFastBins();
}

void EAHeap::Clear()
{
    field_0x574 = 0;
    SetOption(3, 0);
    SetOption(10, 0);
}

// Wii: this heap, or the one of its fallbacks that holds the address; 0 for none.
EAHeap *EAHeap::FindHeapForAddress(const void *address) const
{
    if (FindCoreBlockForAddress(address))
        return (EAHeap *)this;
    if (mNextHeap) {
        EAHeap *heap = mNextHeap->FindHeapForAddress(address);
        if (heap)
            return heap;
    }
    if (mNextHeap2) {
        EAHeap *heap = mNextHeap2->FindHeapForAddress(address);
        if (heap)
            return heap;
    }
    return 0;
}
