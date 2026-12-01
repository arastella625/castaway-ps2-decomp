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
};

#endif
