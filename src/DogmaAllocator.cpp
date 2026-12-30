#include "AptValueGCAllocator.h"
#include "Apt.h"

extern "C" void *memset(void *dest, int value, unsigned int size); // 0x47C480

void *DOGMA_PoolManager::operator new(unsigned int size)
{
    return gAptFuncs.mMemAlloc(size);
}

void DOGMA_PoolManager::operator delete(void *block, unsigned int size)
{
    gAptFuncs.mMemFreeSize(block, size);
}

// BUG: mMinAllocation takes the maximum's low four bits, in both builds; minAllocation is never
// read. A maximum of 0 (the values' pool) leaves the minimum 0.
DOGMA_PoolManager::DOGMA_PoolManager(unsigned int firstPoolSize, unsigned int poolSize,
                                     unsigned int minAllocation, unsigned int maxAllocation,
                                     unsigned char nextOffset, bool storeSize, unsigned char sizeOffset,
                                     bool storePrev, unsigned char prevOffset, bool flag30)
    : mFreeBlocks(0), mPools(0), mPoolSize(poolSize), mMaxAllocation(maxAllocation), mStoreSize(storeSize),
      mStorePrev(storePrev), mFlag30(flag30), mOutside(0), mAllocations(0), mFreeBlockCount(0)
{
    mFreeBlocks = (void ***)gAptFuncs.mMemAlloc(maxAllocation + 4);
    if (firstPoolSize < 16)
        firstPoolSize = 16;
    mPools = (_DOGMA_MemPool *)gAptFuncs.mMemAlloc(firstPoolSize);
    memset(mFreeBlocks, 0, maxAllocation + 4);
    mNextOffset = nextOffset >> 2;
    mSizeOffset = sizeOffset >> 2;
    mPrevOffset = prevOffset >> 2;
    if (mPools)
        mPools->SetupPool(0, firstPoolSize);
    mMinAllocation = maxAllocation;
}

#ifdef NON_MATCHING
// Every instruction matches (45 of 46 aligned, one nop too many in each loop): both loops are
// five instructions with a call inside, which the game's assembler left alone and
// tools/asm_filter.py pads to six.
DOGMA_PoolManager::~DOGMA_PoolManager()
{
    gAptFuncs.mMemFreeSize(mFreeBlocks, mMaxAllocation + 4);
    _DOGMA_MemPool *pool = mPools;
    do {
        _DOGMA_MemPool *next = pool->GetNextPool();
        gAptFuncs.mMemFree(pool);
        pool = next;
    } while (pool);
    _OutsideAllocationT *outside = mOutside;
    while (outside) {
        _OutsideAllocationT *next = outside->mNext;
        gAptFuncs.mMemFree(outside);
        outside = next;
    }
}
#endif

void *DOGMA_PoolManager::GetFirstOutsideAllocation()
{
    if (!mOutside)
        return 0;
    return mOutside->GetReturnedPointer();
}

void *DOGMA_PoolManager::GetNextOutsideAllocation(const void *pointer)
{
    _OutsideAllocationT *next = _OutsideAllocationT::GetStructPointerFromReturnedPointer(pointer)->mNext;
    if (!next)
        return 0;
    return next->GetReturnedPointer();
}

void *DOGMA_PoolManager::Allocate(unsigned int size)
{
    unsigned int blockSize = ToNextValidSize(size);
    mAllocations++;
    if (blockSize > mMaxAllocation) {
        _OutsideAllocationT *outside =
            (_OutsideAllocationT *)gAptFuncs.mMemAlloc(size + _OutsideAllocationT::GetStructOverHead());
        outside->mPrev = 0;
        outside->mNext = mOutside;
        if (mOutside)
            mOutside->mPrev = outside;
        mOutside = outside;
        return outside->GetReturnedPointer();
    }
    if (HasFreeBlockBySize(blockSize))
        return ConsumeFreeBlockBySize(blockSize);
    _DOGMA_MemPool *pool = mPools;
    do {
        if (pool->CanFitBytes(blockSize))
            return pool->ConsumeBytes(blockSize);
        pool = pool->GetNextPool();
    } while (pool);
    _DOGMA_MemPool *newPool = (_DOGMA_MemPool *)gAptFuncs.mMemAlloc(mPoolSize);
    newPool->SetupPool(mPools, mPoolSize);
    mPools = newPool;
    return newPool->ConsumeBytes(blockSize);
}

int DOGMA_PoolManager::Deallocate(void *block, unsigned int size)
{
    unsigned int blockSize = ToNextValidSize(size);
    mAllocations--;
    if (blockSize > mMaxAllocation) {
        size += _OutsideAllocationT::GetStructOverHead();
        _OutsideAllocationT *outside = _OutsideAllocationT::GetStructPointerFromReturnedPointer(block);
        if (outside->mNext)
            outside->mNext->mPrev = outside->mPrev;
        if (outside->mPrev)
            outside->mPrev->mNext = outside->mNext;
        if (mOutside == outside)
            mOutside = outside->mNext;
        gAptFuncs.mMemFreeSize(outside, size);
        return 0;
    }
    AddFreeBlockBySize(block, blockSize);
    return 1;
}

void *DOGMA_PoolManager::ConsumeFreeBlockBySize(unsigned int size)
{
    unsigned int index = size >> 2;
    void **block = mFreeBlocks[index];
    void **next = (void **)block[mNextOffset];
    mFreeBlockCount--;
    mFreeBlocks[index] = next;
    if (mStorePrev && next)
        next[mPrevOffset] = 0;
    return block;
}

void DOGMA_PoolManager::AddFreeBlockBySize(void *block, unsigned int size)
{
    unsigned int index = size >> 2;
    void **first = mFreeBlocks[index];
    void **words = (void **)block;
    mFreeBlockCount++;
    mFreeBlocks[index] = words;
    words[mNextOffset] = first;
    if (mStoreSize)
        words[mSizeOffset] = (void *)size;
    if (mStorePrev) {
        if (first)
            first[mPrevOffset] = words;
        words[mPrevOffset] = 0;
    }
}

// Rounds up to words.
unsigned int DOGMA_PoolManager::ToNextValidSize(unsigned int size)
{
    if (size & 3) {
        size &= ~3;
        size += 4;
    }
    if (size < mMinAllocation)
        size = mMinAllocation;
    return size;
}
