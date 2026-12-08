#ifndef BASE_NGC_ESEMAPHORE_H
#define BASE_NGC_ESEMAPHORE_H

#include "common/types.h"

// Wii: ESemaphore (base/ngc), a counting semaphore. The Wii one wraps an OSSemaphore; the
// PS2 one keeps the count itself and makes a kernel semaphore of at most 2 for the waits.
// The Wii also has a constructor, destructor, Acquire and Release, and a vtable whose
// pointer is presumably at 0, as ESyncObject's is. 0x14 bytes: EMsgQueue holds two.
class ESemaphore {
public:
    u8 pad_0x0[0x4];
    int mSemaId;    // 0x04  the kernel semaphore (Wii 4: the OSSemaphore's address)
    int mCount;     // 0x08  Wii 8, the count Create was given
    int field_0xc;  // 0x0C  0 from Create
    int mMaxCount;  // 0x10  the count when Create is given -1

    bool Create(int count, int maxCount); // 0x3E1E38
    void Destroy();                       // 0x3E1EA0
};

#endif
