#ifndef BASE_CORE_ENGINE_DEPENDENCIES_EAHEAP_H
#define BASE_CORE_ENGINE_DEPENDENCIES_EAHEAP_H

#pragma interface

#include "base/core/GeneralAllocator.h"
#include "base/core/FastAllocPool.h"
#include "base/core/EThreadMutex.h"

// Wii: PPMMutexLock and PPMMutexUnlock, the platform mutex calls the heaps use.
void PPMMutexLock(void *mutex);   // 0x3D8428
void PPMMutexUnlock(void *mutex); // 0x3D8510

// Holds a PPM mutex for a scope when there is one. Our name: the Wii inlines it too, and the
// game keeps the pointer in a stack slot, the sign of an object whose address is taken.
class PPMMutexAutoLock {
public:
    void *mMutex;

    PPMMutexAutoLock(void *mutex) : mMutex(mutex)
    {
        if (mMutex)
            PPMMutexLock(mMutex);
    }
    ~PPMMutexAutoLock()
    {
        if (mMutex)
            PPMMutexUnlock(mMutex);
    }
};

// Wii: ProtectedAllocPool, a FastAllocPool with a lock (+0x1C, after FastAllocPool's vptr; the
// Wii has it at 0x1C too). EAHeap::Free takes the lock and then calls 0x3DDC70, which has
// FastAllocPool::Free's body but is a real call on PS2, so it is declared here out of line
// (our placement: the Wii inlines it and no PS2 name list places the address).
class ProtectedAllocPool : public FastAllocPool {
public:
    EMutex mMutex; // 0x1C

    ProtectedAllocPool(char *name, void *block, int size, int count); // 0x3DF8D0
    virtual ~ProtectedAllocPool();                                    // 0x3DF980
    void *Alloc();          // 0x3DDC48, out of line like Free
    void Free(void *block); // 0x3DDC70
};

// Wii: AllocPoolManager<ProtectedAllocPool>, the small-block pools tried before a heap.
template <class Pool> class AllocPoolManager {
public:
    void *AttemptPoolAlloc(unsigned int size, unsigned int alignment);
    Pool *FindPoolForBlock(void *block);
};

// Wii: EAHeap, a named GeneralAllocator that falls back to up to two other heaps before
// warning that it is full. The Wii offsets are 0x13 lower from the heap id on.
class EAHeap : public EA::Allocator::GeneralAllocator {
public:
    u8 mHeapID;          // 0x538: from s_nNextHeapID
    u8 pad_0x539[0x3];
    void *mMutex;        // 0x53C
    u8 pad_0x540[0x28];
    const char *mHeapName; // 0x568
    EAHeap *mNextHeap;   // 0x56C: tried when this one is full
    EAHeap *mNextHeap2;  // 0x570: tried after that
    u32 field_0x574;     // 0x574: cleared by Clear

    EAHeap(const char *name, void *core, u32 size, EAHeap *nextHeap, EAHeap *nextHeap2);
    bool Init(void *core, u32 size);
    void *MallocWrapper(u32 size, int flags);
    void *Malloc(u32 size, int flags);
    void *MallocAlignedWrapper(u32 size, u32 alignment, u32 offset, int flags);
    void *MallocAligned(u32 size, u32 alignment, u32 offset, int flags);
    void *CallocWrapper(u32 count, u32 size, int flags);
    void *Calloc(u32 count, u32 size, int flags);
    void WarnHeapFull(u32 size); // 0x3BDF20
    void Free(void *block);
    EAHeap *FindHeapForAddress(const void *address) const; // 0x3C00E0
    void Compact();
    void Clear();

    static u8 s_nNextHeapID;                                        // 0x49F8CC
    static AllocPoolManager<ProtectedAllocPool> *s_protectedPoolManager; // 0x50A754
};

// Wii: MainHeap, the heap everything allocates from by default (0x3BD250).
EAHeap *MainHeap();

#endif
