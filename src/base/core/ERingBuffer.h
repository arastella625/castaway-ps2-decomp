#ifndef BASE_CORE_ERINGBUFFER_H
#define BASE_CORE_ERINGBUFFER_H

#include "base/core/EThreadMutex.h"

// A byte queue in a ring, with a lock. Our name: the Wii has no copy.
class ERingBuffer {
public:
    int field_0x0;
    u8 *mData;     // 0x04
    u32 mCapacity; // 0x08
    u32 mCount;    // 0x0C  bytes waiting
    u32 mStart;    // 0x10  where the oldest is
    EMutex mMutex; // 0x14

    // Neither checks that the data fits.
    void Write(const u8 *data, int size);         // 0x3DD9E0
    void WriteUncached(const u8 *data, int size); // 0x3DDAE8
};

#endif
