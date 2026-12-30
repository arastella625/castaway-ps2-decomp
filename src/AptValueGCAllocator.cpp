#include "AptValueGCAllocator.h"
#include "Apt.h"

void *AptValueGC_PoolManager::AllocateAptValueGC(unsigned int size)
{
    _AptValueGC_MemItem *item = (_AptValueGC_MemItem *)Allocate(size);
    item->SetIsAllocated(snOffsetToStoreSize, true);
    return item;
}

void AptValueGC_PoolManager::DeallocateAptValueGC(AptValueGC *value, unsigned int size)
{
    if (Deallocate(value, size))
        ((_AptValueGC_MemItem *)value)->SetIsAllocated(snOffsetToStoreSize, false);
}

// The value after this one: the rest of its slab, the older slabs, then the outside
// allocations. A free block is stepped over by the size stored in it.
AptValue *AptValueGC_PoolManager::GetNextAptValue(const AptValue *value)
{
    _DOGMA_MemPool *pool = mPools;
    do {
        if (pool->PtrIsInThisPool(value))
            break;
        pool = pool->GetNextPool();
    } while (pool);
    if (!pool)
        return (AptValue *)GetNextOutsideAllocation(value);
    _AptValueGC_MemItem *item = (_AptValueGC_MemItem *)value;
    if (item->IsAllocated(snOffsetToStoreSize))
        item = (_AptValueGC_MemItem *)((u8 *)value + AptGetSizeOfAptValue(value));
    else
        item = (_AptValueGC_MemItem *)((u8 *)value + item->GetSize(snOffsetToStoreSize));
    if (!pool->PtrIsInThisPool(item)) {
        pool = pool->GetNextPool();
        if (pool)
            item = (_AptValueGC_MemItem *)pool->GetFirstItem();
    }
    while (pool) {
        while (pool->PtrIsInThisPool(item)) {
            if (item->IsAllocated(snOffsetToStoreSize))
                return (AptValue *)item;
            item = (_AptValueGC_MemItem *)((u8 *)item + item->GetSize(snOffsetToStoreSize));
        }
        pool = pool->GetNextPool();
        item = (_AptValueGC_MemItem *)pool->GetFirstItem();
    }
    return (AptValue *)GetFirstOutsideAllocation();
}

AptValue *AptValueGC_PoolManager::GetFirstAptValue()
{
    _DOGMA_MemPool *pool = mPools;
    do {
        _AptValueGC_MemItem *item = (_AptValueGC_MemItem *)pool->GetFirstItem();
        while (pool->PtrIsInThisPool(item)) {
            if (item->IsAllocated(snOffsetToStoreSize))
                return (AptValue *)item;
            item = (_AptValueGC_MemItem *)((u8 *)item + item->GetSize(snOffsetToStoreSize));
        }
        pool = pool->GetNextPool();
    } while (pool);
    return 0;
}

// The smallest value size, at least 12, is the pool's minimum. The Wii also finds the largest
// and drops it.
void AptValueGC_PoolManager::StaticInitialize()
{
    snOffsetToStoreNext = 4;
    snOffsetToStoreSize = 0;
    snOffsetToStorePrev = 8;
    unsigned int smallest = 1000000;
    for (int i = 1; i < 0x2f; i++) {
        unsigned int size = AptValueSizesByVType[i];
        if (size < smallest)
            smallest = size;
    }
    snMaxAllocation = 0;
    if (smallest < 12)
        smallest = 12;
    snMinAllocation = smallest;
}
