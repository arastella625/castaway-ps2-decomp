#ifndef APTVALUEGCALLOCATOR_H
#define APTVALUEGCALLOCATOR_H

#include "common/types.h"

class AptValue;
class AptValueGC;

// Wii: _DOGMA_MemPool, the header of one slab of memory; its blocks follow it. Its members are
// functions of their own on Wii and inlined on PS2.
struct _DOGMA_MemPool {
    _DOGMA_MemPool *mNext; // 0x0
    unsigned int mSize;    // 0x4: the bytes for blocks
    unsigned int mFree;    // 0x8: how many of them no block has taken yet

    _DOGMA_MemPool *GetNextPool() const { return mNext; }
    void *GetFirstItem() { return this + 1; }
    void SetupPool(_DOGMA_MemPool *next, unsigned int bytes)
    {
        mNext = next;
        mSize = bytes - 15;
        mFree = bytes - 15;
    }
    bool CanFitBytes(unsigned int size) const { return mFree >= size; }
    void *ConsumeBytes(unsigned int size)
    {
        unsigned int used = mSize - mFree;
        mFree -= size;
        return (u8 *)this + (used + sizeof(_DOGMA_MemPool));
    }
    // Is this address among the blocks handed out so far?
    int PtrIsInThisPool(const void *pointer) const
    {
        if (pointer >= this + 1 && pointer < (const u8 *)this + (mSize - mFree + sizeof(_DOGMA_MemPool)))
            return 1;
        return 0;
    }
};

// Wii: DOGMA_PoolManager (DogmaAllocator.cpp), the fixed-size block pools Apt allocates its
// values and string buffers from. Freed blocks wait on one list per size; a block larger than
// mMaxAllocation comes from the game's own allocator, behind an _OutsideAllocationT. 0x20 bytes.
class DOGMA_PoolManager {
public:
    // Wii: _OutsideAllocationT, the links before a block too large for the pools.
    struct _OutsideAllocationT {
        _OutsideAllocationT *mNext; // 0x0
        _OutsideAllocationT *mPrev; // 0x4

        static unsigned int GetStructOverHead() { return sizeof(_OutsideAllocationT); }
        void *GetReturnedPointer() { return this + 1; }
        static _OutsideAllocationT *GetStructPointerFromReturnedPointer(const void *pointer)
        {
            return (_OutsideAllocationT *)((u8 *)pointer - GetStructOverHead());
        }
    };

    void ***mFreeBlocks;             // 0x00: the first free block of each size, by size / 4
    _DOGMA_MemPool *mPools;          // 0x04: the newest first
    unsigned int mPoolSize;          // 0x08: of the slabs after the first
    unsigned int mMaxAllocation;     // 0x0C
    // Where a free block keeps its links, in words. The names are ours, after the Wii's
    // snOffsetToStore... statics, which the constructor's caller passes.
    unsigned int mNextOffset : 8;    // 0x10
    unsigned int mSizeOffset : 8;    // 0x11
    unsigned int mPrevOffset : 8;    // 0x12
    unsigned int mMinAllocation : 4; // 0x13, bits 24-27
    unsigned int mStoreSize : 1;     // bit 28
    unsigned int mStorePrev : 1;     // bit 29
    unsigned int mFlag30 : 1;        // bit 30: the constructor's last argument; nothing reads it
    unsigned int mUnused31 : 1;      // bit 31
    _OutsideAllocationT *mOutside;   // 0x14
    int mAllocations;                // 0x18: blocks in use
    int mFreeBlockCount;             // 0x1C

    static void *operator new(unsigned int size);               // 0x3AD3E0
    static void operator delete(void *block, unsigned int size); // 0x3AD408

    DOGMA_PoolManager(unsigned int firstPoolSize, unsigned int poolSize, unsigned int minAllocation,
                      unsigned int maxAllocation, unsigned char nextOffset, bool storeSize,
                      unsigned char sizeOffset, bool storePrev, unsigned char prevOffset,
                      bool flag30); // 0x3AD440
    ~DOGMA_PoolManager();           // 0x3AD5C0

    void *GetFirstOutsideAllocation();                   // 0x3AD678
    void *GetNextOutsideAllocation(const void *pointer); // 0x3AD698
    void *Allocate(unsigned int size);                   // 0x3AD6B8
    // Returns 1 when the block went back to a pool, 0 when the game's allocator took it.
    int Deallocate(void *block, unsigned int size);      // 0x3AD7F8
    void *ConsumeFreeBlockBySize(unsigned int size);     // 0x3AD8C0
    void AddFreeBlockBySize(void *block, unsigned int size); // 0x3AD930
    unsigned int ToNextValidSize(unsigned int size);     // 0x3AD9D0

    bool HasFreeBlockBySize(unsigned int size) { return mFreeBlocks[size >> 2] != 0; }
};

// Wii: _AptValueGC_MemItem, a block of the garbage-collected pool seen from outside: whether a
// value is in it and, if not, its size. The word sits at snOffsetToStoreSize, 0 or 4.
struct _AptValueGC_MemItem {
    struct Word {
        unsigned int mIsAllocated : 1; // bit 0
        unsigned int mHalfSize : 31;   // bits 1-31
    };
    Word mWords[2]; // 0x0

    void SetIsAllocated(unsigned int offset, bool allocated)
    {
        if (offset == 4)
            mWords[1].mIsAllocated = allocated;
        else if (offset == 0)
            mWords[0].mIsAllocated = allocated;
    }
    unsigned int IsAllocated(unsigned int offset)
    {
        if (offset == 4)
            return mWords[1].mIsAllocated;
        if (offset == 0)
            return mWords[0].mIsAllocated;
        return 0;
    }
    unsigned int GetSize(unsigned int offset)
    {
        if (offset == 4)
            return mWords[1].mHalfSize << 1;
        if (offset == 0)
            return mWords[0].mHalfSize << 1;
        return 0;
    }
};

// Wii: AptValueGC_PoolManager, the pool for garbage-collected values, whose blocks can be
// walked. Its Deallocate also clears the block's allocated flag.
class AptValueGC_PoolManager : public DOGMA_PoolManager {
public:
    static unsigned char snOffsetToStorePrev; // 0x50A740
    static unsigned char snOffsetToStoreNext; // 0x50A741
    static unsigned char snOffsetToStoreSize; // 0x50A742
    static unsigned int snMaxAllocation;      // 0x50A744
    static unsigned char snMinAllocation;     // 0x50A748

    // Inline bodies in Apt.h, after gAptFuncs (AptAllocatorInitialize, AptAllocatorShutdown).
    static void *operator new(unsigned int size);
    static void operator delete(void *block, unsigned int size);
    AptValueGC_PoolManager(unsigned int firstPoolSize, unsigned int poolSize);
    ~AptValueGC_PoolManager();

    // Sets the block's allocated flag after DOGMA_PoolManager::Allocate.
    void *AllocateAptValueGC(unsigned int size); // 0x3ACFC8
    void DeallocateAptValueGC(AptValueGC *value, unsigned int size); // 0x3AD028
    AptValue *GetNextAptValue(const AptValue *value); // 0x3AD090
    AptValue *GetFirstAptValue();                     // 0x3AD2A0
    static void StaticInitialize();                   // 0x3AD368
};

extern DOGMA_PoolManager *gpNonGCPoolManager;      // 0x529918
extern AptValueGC_PoolManager *gpGCPoolManager;    // 0x52991C

#endif
