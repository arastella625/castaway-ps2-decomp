#include "base/core/engine/dependencies/EAHeap.h"

// The heap Apt allocates from. The two calls below are not EAHeap::Malloc and Free: they try
// the small-block pools first and then the heaps at +0x56C and +0x570. Names ours.
class AptEAHeap : public EAHeap {
public:
    AptEAHeap();
    void *PoolMalloc(u32 size, int flags); // 0x3C0230
    void PoolFree(void *block);            // 0x3C02F0
};
AptEAHeap *AptHeap(); // 0x3BF960

void *SimsAptMalloc(unsigned int size)
{
    return AptHeap()->PoolMalloc(size, 0);
}

void SimsAptFreeFunc(void *block)
{
    if (block)
        AptHeap()->PoolFree(block);
}
