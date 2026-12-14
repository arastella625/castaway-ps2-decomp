#ifndef BASE_NGC_ESEMAPHORE_H
#define BASE_NGC_ESEMAPHORE_H

#pragma interface

#include "common/types.h"
#include "base/core/ESyncObject.h"

// Wii: ESemaphore (base/ngc), a counting semaphore. The Wii one wraps an OSSemaphore; the
// PS2 one keeps the count itself and makes a kernel semaphore of at most 2 for the waits.
// An ESyncObject: the constructor calls ESyncObject's and the destructor ends in it, so the
// vptr is at 0. 0x14 bytes: EMsgQueue holds two.
class ESemaphore : public ESyncObject {
public:
    int mSemaId;    // 0x04  the kernel semaphore, -1 for none (Wii 4: the OSSemaphore's address)
    int mCount;     // 0x08  Wii 8, the count Create was given
    int field_0xc;  // 0x0C  0 from Create
    int mMaxCount;  // 0x10  the count when Create is given -1

    ESemaphore();                         // 0x3E1D90
    virtual ~ESemaphore();                // 0x3E1DD8
    // Wii: waits up to timeout (~0 forever). PS2 counts in mCount with interrupts off.
    virtual bool Acquire(u32 timeout);    // 0x3E1ED0
    virtual bool Release();               // 0x3E1F98
    bool Create(int count, int maxCount); // 0x3E1E38
    void Destroy();                       // 0x3E1EA0
    // PS2 only (the Wii has no such members): out-of-line reads of the two counts, which
    // BackgroundImpl::Main compares before releasing Flush's semaphore. The names are ours.
    int GetMaxCount(); // 0x3E2080
    int GetCount();    // 0x3E2090
};

#endif
