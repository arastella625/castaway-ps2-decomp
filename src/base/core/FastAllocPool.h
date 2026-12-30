#ifndef BASE_CORE_FASTALLOCPOOL_H
#define BASE_CORE_FASTALLOCPOOL_H

#pragma interface

#include "common/types.h"

// Wii: FastAllocPool, fixed-size blocks carved from one buffer, the free ones linked through
// their second word and marked 'EERF' in their first. Wii keeps the vptr at 0 and the fields
// from 4; PS2 puts the vptr after them (0x18), so PS2 = Wii - 4. PS2 vtable 0x4FE410: the
// constructor (0x3DF7A0) and destructor (0x3DF810) store it.
class FastAllocPool {
public:
    // The head of every block. A struct, not two casts: with it GCC knows that Free's stores can't
    // change a pointer variable (FastParticleEmitter::FreeParticlePackets keeps the pool in a
    // register). Name ours.
    struct Block {
        u32 mMark;   // 0x0
        void *mNext; // 0x4  while it is free
    };

    void *mBlock;   // 0x00
    void *mEnd;     // 0x04  the last byte of the buffer
    void *mFree;    // 0x08  the free list's head
    int mCount;     // 0x0C
    int mSize;      // 0x10  bytes per block
    u32 mAlign;     // 0x14  the largest power of two that divides every block's address
    // vptr            0x18

    FastAllocPool(char *name, void *block, int size, int count);
    virtual ~FastAllocPool();

    void Init(void *block, int size, int count);

    // Wii: Alloc, Contains and Free, inlined on PS2 (ResourceBehaviorTree's operator new and
    // delete). A block in use is marked 'USED' (0x44455355), a free one 'EERF'.
    void *Alloc()
    {
        Block *block = (Block *)mFree;
        if (block) {
            mFree = block->mNext;
            block->mMark = 0x44455355;
        }
        return block;
    }
    bool Contains(void *block) const { return block >= mBlock && block <= mEnd; }
    // Our names: whether the whole buffer is below or above an address.
    bool IsBelow(const void *block) const { return block > mEnd; }
    bool IsAligned(u32 alignment) const { return mAlign >= alignment; }
    bool IsAbove(const void *block) const { return block < mBlock; }
    void Free(void *block)
    {
        if (block) {
            ((Block *)block)->mMark = 0x45455246;
            ((Block *)block)->mNext = mFree;
            mFree = block;
        }
    }
};

#endif
