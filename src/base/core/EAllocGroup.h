#ifndef BASE_CORE_EALLOCGROUP_H
#define BASE_CORE_EALLOCGROUP_H

#include "base/core/ENodeList.h"

class EAHeap;

// Wii: EAllocGroup, a list of heap blocks that are freed together. Small requests are cut from
// the block at the tail; a request of a whole block or more, or with an alignment above 16, gets
// its own block at the head.
class EAllocGroup : public ENodeList {
public:
    EAHeap *mHeap;  // 0x0C
    u32 mBlockSize; // 0x10
    int mUsed;      // 0x14  of the tail block; two blocks' worth when there is none yet

    EAllocGroup(int blockSize);            // 0x3BE258
    ~EAllocGroup() { DeallocateAll(); }
    void SetAllocHeap(EAHeap *heap);       // 0x3BE2A0
    void *Alloc(u32 size, int alignment);  // 0x3BE2A8
    void Validate();                       // 0x3BE388
    void DeallocateAll();                  // 0x3BE390
    inline void DeallocateAllInline();     // its body, which MoveContents inlines
    void MoveContents(EAllocGroup &other); // 0x3BE3F8
    void RemoveAllocExternal(void *block); // 0x3BE490

    // Adds a block the caller allocated from the same heap.
    void AllocExternal(void *block) { AddHead((u32)block); }
};

#endif
