#ifndef BASE_CORE_EGROWPOOL_H
#define BASE_CORE_EGROWPOOL_H

#include "common/types.h"

// Wii: EGrowPool, blocks of one size cut from 4 KB segments. A segment's first word links to the
// next segment; a free block's first word links to the next free block. Blocks of more than
// 0x7FC bytes come straight from the heap, because fewer than two would fit.
class EGrowPool {
public:
    struct Link {
        Link *mNext;   // 0x0
        Link *mBlocks; // 0x4  only in a segment, and only inside FreeUnusedSegments
    };
    enum { kSegmentSize = 0x1000, kMaxPooledSize = 0x7FC };

    Link *mFree;     // 0x0
    Link *mSegments; // 0x4
    int mSize;       // 0x8  one block, set by the first allocation

    EGrowPool();
    ~EGrowPool();

    void Init();
    void *Grow(); // our name: what an allocation calls when no block is free
    void Reset();
    void FreeUnusedSegments();
};

#endif
