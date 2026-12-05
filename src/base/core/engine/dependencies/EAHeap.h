#ifndef BASE_CORE_ENGINE_DEPENDENCIES_EAHEAP_H
#define BASE_CORE_ENGINE_DEPENDENCIES_EAHEAP_H

#include "base/core/GeneralAllocator.h"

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

class ProtectedAllocPool;

// Wii: AllocPoolManager<ProtectedAllocPool>, the small-block pools tried before a heap.
template <class Pool> class AllocPoolManager {
public:
    void *AttemptPoolAlloc(unsigned int size, unsigned int alignment);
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
    void Compact();
    void Clear();

    static u8 s_nNextHeapID;                                        // 0x49F8CC
    static AllocPoolManager<ProtectedAllocPool> *s_protectedPoolManager; // 0x50A754
};

#endif
