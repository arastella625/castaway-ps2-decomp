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

    // The heap is laid out like Doug Lea's public malloc: memory is cut into chunks, each with
    // its size (header included) in front, and free ones are on rings, the bins.
    struct Chunk {
        u32 mPriorSize; // 0x0  the size of the chunk before this one, when that one is free
        u32 mSize;      // 0x4  the low bits are flags; so is the top one, with kInternal
        Chunk *mPrev;   // 0x8  only in a free chunk
        Chunk *mNext;   // 0xC
    };
    enum {
        kPriorInUse = 1,  // the chunk before this one is in use
        kMapped = 2,      // the chunk is a block of its own
        kInternal = 4     // the chunk is in a fast bin
    };

    // Wii: CoreBlock, memory the heap was given or took, on a ring. The Wii packs the flags into
    // bytes, so its fields are lower.
    struct CoreBlock {
        Chunk *mFirstChunk;
        u32 mSize;                  // 0x04
        u32 field_0x8;              // 0x08  AddCore sets it to the size too
        u32 field_0xc;
        bool mShouldFree;           // 0x10
        bool mShouldTrim;           // 0x14  FreeCore: free it at the end. AddCore sets it like mShouldFree
        u32 field_0x18;             // 0x18  AddCore's shouldTrimCore
        CoreFreeFunction mCoreFree; // 0x1C
        void *mContext;             // 0x20
        CoreBlock *mPrev;           // 0x24
        CoreBlock *mNext;           // 0x28
    };

    typedef void (*DebugFunction)(const char *text, void *context);

    // The constructor's fields, in its order. An "m" name without "Wii" is ours, from how the
    // allocator is laid out in general; field_ ones are not known.
    u32 field_0x0;
    u32 mFastBinFlags;        // 0x004  bit 0: Wii Compact tests it before ClearFastBins
    bool field_0x8;           // 0x008  true
    Chunk *mFastBins[10];     // 0x00C  chunks of one size each, not joined to their neighbours
    // The links of 128 rings: ring n's are where a chunk two entries lower would have them. The
    // first is for chunks not sorted yet.
    Chunk *mBins[256];        // 0x034
    u32 mBinBitmap[4];        // 0x434
    Chunk *mTopChunk;         // 0x444
    Chunk *mLastRemainder;    // 0x448
    CoreBlock mHeadCoreBlock; // 0x44C: the ring's own block, with no memory
    u32 field_0x478;
    u32 field_0x47c;
    bool field_0x480;         // 0x480  true
    bool field_0x484;
    u8 field_0x488;           // 0x488  9
    u8 field_0x489;           // 0x489  10
    u32 field_0x48c;
    u32 field_0x490;
    u32 field_0x494;
    u32 field_0x498;
    u32 field_0x49c;
    u32 field_0x4a0;
    u32 field_0x4a4;
    u32 field_0x4a8;
    u32 field_0x4ac;
    CoreBlock *field_0x4b0[2];
    void *field_0x4b8;        // 0x4B8  Init points the pair at 0x4B0, an empty ring
    void *field_0x4bc;
    void *field_0x4c0;
    void *field_0x4c4;
    u32 field_0x4c8;          // 0x4C8  0x100
    DebugFunction mAssertionFailureFunction; // 0x4CC  Wii: SetAssertionFailureFunction
    void *mAssertionFailureContext;          // 0x4D0
    DebugFunction mTraceFunction;            // 0x4D4
    void *mTraceContext;                     // 0x4D8
    u32 field_0x4dc;
    u32 field_0x4e0;
    u32 field_0x4e4;
    u32 field_0x4e8;          // 0x4E8  0x1000, the page size
    u32 field_0x4ec;          // 0x4EC  0x400000
    u32 field_0x4f0;          // 0x4F0  0x100000
    u32 field_0x4f4;
    char mName[0x40];         // 0x4F8
    u8 mHeapID;               // 0x538  EAHeap's constructor sets it from s_nNextHeapID
    void *mMutex;             // 0x53C  0 for a heap one thread uses
    u8 mMutexData[0x20];      // 0x540
    u8 mFillFree;             // 0x560  0xDD: debug fill bytes
    u8 mFillDelayedFree;      // 0x561  0xDE
    u8 mFillNew;              // 0x562  0xCD
    u8 mFillGuard;            // 0x563  0xAB
    u8 mFillUnusedCore;       // 0x564  0xFE
    s8 field_0x565;           // 0x565  1 once the init callbacks have been called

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
    Chunk *FindAndSetNewTopChunk();                              // 0x3C1480
    void *ReallocInternal(void *block, u32 size, int flags);     // 0x3C2758
    // Writes bytes as hex pairs and then as characters, in plain or 16-bit text. Name ours.
    int DescribeData(const void *data, u32 size, char *text, u16 *wideText, u32 textSize); // 0x3C1578
    // Writes a chunk's address, size, data and flags. Returns the length. Name ours.
    int DescribeChunk(Chunk *chunk, char *text, u32 size, bool endRecord); // 0x3C1778
    u32 GetUsableSize(void *block);                              // 0x3C2C58  name ours
    bool AddCore(void *core, u32 size, bool shouldFreeCore, bool shouldTrimCore,
                 CoreFreeFunction coreFree, void *context);      // 0x3C2D00
    Chunk *ExtendCoreInternal(u32 size);                         // 0x3C2F38
    Chunk *AddCoreInternal(u32 size);                            // 0x3C3028
    u32 TrimCore(u32 size);                                      // 0x3C3180
    static int GetLargeBinIndex(u32 size);                       // 0x3D8620  name ours

    Chunk *GetUnsortedBin() { return (Chunk *)mBins; }
    void SetTopChunk(Chunk *chunk)
    {
        mTopChunk = chunk;
        chunk->mNext = chunk;
        chunk->mPrev = chunk;
    }
    void MakeTopChunk(Chunk *chunk, u32 size);
    // Puts a chunk at the front of the unsorted bin.
    void AddUnsorted(Chunk *chunk);
    bool IsFence(Chunk *chunk) const;
    void SetAllocatorName(const char *name);
    // Wii's names. The trace is empty in this build, and the assertion only calls it.
    static void AssertionFailureFunctionDefault(const char *text, void *context); // 0x3D86B0
    static void TraceFunctionDefault(const char *text, void *context);            // 0x3D86E8
    void SetAssertionFailureFunction(DebugFunction function, void *context);      // 0x3D86D0
};

} // namespace Allocator
} // namespace EA

#endif
