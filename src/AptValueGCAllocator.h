#ifndef APTVALUEGCALLOCATOR_H
#define APTVALUEGCALLOCATOR_H

#include "common/types.h"

class AptValueGC;

// Wii: DOGMA_PoolManager (AptValueGCAllocator.cpp), the fixed-size block pools Apt allocates
// its values and string buffers from. Only what callers use is declared.
class DOGMA_PoolManager {
public:
    void *Allocate(unsigned int size);            // 0x3AD6B8
    int Deallocate(void *block, unsigned int size); // 0x3AD7F8
};

// Wii: AptValueGC_PoolManager, the pool for garbage-collected values. Its Deallocate also
// clears the block's allocated flag.
class AptValueGC_PoolManager : public DOGMA_PoolManager {
public:
    // Sets the block's allocated flag after DOGMA_PoolManager::Allocate.
    void *AllocateAptValueGC(unsigned int size); // 0x3ACFC8
    void DeallocateAptValueGC(AptValueGC *value, unsigned int size); // 0x3AD028
};

extern DOGMA_PoolManager *gpNonGCPoolManager;      // 0x529918
extern AptValueGC_PoolManager *gpGCPoolManager;    // 0x52991C

#endif
