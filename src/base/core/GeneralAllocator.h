#ifndef BASE_CORE_GENERALALLOCATOR_H
#define BASE_CORE_GENERALALLOCATOR_H

#include "common/types.h"

// Wii: PPMMutexLock and PPMMutexUnlock, the platform mutex calls the heaps use.
// Both return how many times the caller still holds it.
int PPMMutexLock(void *mutex);   // 0x3D8428
int PPMMutexUnlock(void *mutex); // 0x3D8510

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

namespace EA {
namespace Allocator {

// Wii: EA::Allocator::GeneralAllocator, EA's heap. Only the name and the option bits are
// placed: PS2 keeps the name at 0x4F8 (Wii 0x4E5).
class GeneralAllocator {
public:
    typedef u32 (*CoreFreeFunction)(GeneralAllocator *allocator, void *core, u32 size, void *context);

    // Wii: CoreBlock, memory the heap was given or took, on a ring. The Wii packs the flags into
    // bytes, so its fields are lower. Which link is which is a guess.
    struct CoreBlock {
        u32 field_0x0;
        u32 mSize;                  // 0x04
        u32 field_0x8[2];
        bool mShouldFree;           // 0x10
        bool mShouldTrim;           // 0x14
        u32 field_0x18;
        CoreFreeFunction mCoreFree; // 0x1C
        void *mContext;             // 0x20
        CoreBlock *mPrev;           // 0x24
        CoreBlock *mNext;           // 0x28
    };

    u32 field_0x0;
    unsigned int mFastBinsEnabled : 1; // 0x4, bit 0: Wii Compact tests it before ClearFastBins
    unsigned int mFlags : 31;
    u8 pad_0x8[0x444];
    CoreBlock mHeadCoreBlock; // 0x44C: the ring's own block, with no memory
    u8 pad_0x478[0x80];
    char mName[0x40]; // 0x4F8
    u8 mHeapID;       // 0x538  EAHeap's constructor sets it from s_nNextHeapID
    u8 pad_0x539[0x3];
    void *mMutex;     // 0x53C  0 for a heap one thread uses
    u8 pad_0x540[0x28];

    GeneralAllocator(void *core, u32 size, bool shouldFreeCore, bool shouldTrimCore,
                     CoreFreeFunction coreFree, void *context); // 0x3C0A60
    bool Init(void *core, u32 size, bool shouldFreeCore, bool shouldTrimCore,
              CoreFreeFunction coreFree, void *context);        // 0x3C0C50
    void SetOption(int option, int value);                       // 0x3C10B8
    void ClearFastBins();                                        // 0x3C2AA0
    // The bodies of the four below, without the lock.
    void *MallocInternal(u32 size, int flags);                   // 0x3C1958
    void FreeInternal(void *block);                              // 0x3C2130
    void *MallocAlignedInternal(u32 size, u32 alignment, u32 offset, int flags); // 0x3C2348
    void *CallocInternal(u32 count, u32 size, int flags);        // 0x3D8918
    void *Malloc(u32 size, int flags);                           // 0x3D8718
    void *MallocAligned(u32 size, u32 alignment, u32 offset, int flags); // 0x3D87F0
    void *Calloc(u32 count, u32 size, int flags);                // 0x3D8890
    void Free(void *block);                                      // 0x3D8790
    void UnlinkCoreBlock(CoreBlock *block);                      // 0x3D8A50
    CoreBlock *FindCoreBlockForAddress(const void *address) const; // 0x3D8A70
    bool FreeCore(CoreBlock *block, bool trim);                  // 0x3D8AC0
    void SetAllocatorName(const char *name);
};

} // namespace Allocator
} // namespace EA

#endif
