#include "base/core/ERingBuffer.h"

extern "C" void *memcpy(void *to, const void *from, unsigned int size);

void ERingBuffer::Write(const u8 *data, int size)
{
    EMutexLock lock(&mMutex);
    u8 *to = mData + (mStart + mCount) % mCapacity;
    int over = to + size - (mData + mCapacity);
    if (over > 0) {
        int first = size - over;
        memcpy(to, data, first);
        memcpy(mData, data + first, over);
    } else {
        memcpy(to, data, size);
    }
    mCount += size;
}

// The same memory seen past the data cache, so that a DMA transfer reads what was written.
static inline u8 *Uncached(u8 *address)
{
    return (u8 *)(((u32)address & 0x0FFFFFFF) | 0x20000000);
}

void ERingBuffer::WriteUncached(const u8 *data, int size)
{
    EMutexLock lock(&mMutex);
    u8 *to = mData + (mStart + mCount) % mCapacity;
    int over = to + size - (mData + mCapacity);
    if (over > 0) {
        int first = size - over;
        memcpy(Uncached(to), data, first);
        memcpy(Uncached(mData), data + first, over);
    } else {
        memcpy(Uncached(to), data, size);
    }
    mCount += size;
}
