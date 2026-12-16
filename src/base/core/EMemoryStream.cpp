#include "base/core/EMemoryStream.h"

// memcpy, except that up to four bytes are copied in line. A macro because it moves the two
// pointers it is given: as an inline function it copies them first, and the game does not.
#define COPY_SMALL(out, in, size)                                                                            \
    switch (size) {                                                                                          \
    default:                                                                                                 \
        memcpy(out, in, size);                                                                               \
        break;                                                                                               \
    case 4:                                                                                                  \
        *out++ = *in++;                                                                                      \
    case 3:                                                                                                  \
        *out++ = *in++;                                                                                      \
    case 2:                                                                                                  \
        *out++ = *in++;                                                                                      \
    case 1:                                                                                                  \
        *out = *in;                                                                                          \
    case 0:                                                                                                  \
        break;                                                                                               \
    }

EMemoryReadStream::~EMemoryReadStream()
{
}

int EMemoryReadStream::GetPos() const
{
    return mPos;
}

int EMemoryReadStream::Write(const void *buffer, int size)
{
    return 0;
}

EMemoryBufferWriteStream::~EMemoryBufferWriteStream()
{
}

int EMemoryBufferWriteStream::GetPos() const
{
    return mPos;
}

int EMemoryBufferWriteStream::Read(void *buffer, int size)
{
    return 0;
}

int EMemoryWriteStream::GetPos() const
{
    return mPos;
}

int EMemoryWriteStream::Read(void *buffer, int size)
{
    return 0;
}

int EMemoryReadStream::Read(void *buffer, int size)
{
    if (!buffer)
        return 0;
    u8 *to = (u8 *)buffer;
    const u8 *from = mData + mPos;
    mPos += size;
    COPY_SMALL(to, from, size);
    return size;
}

int EMemoryBufferWriteStream::Write(const void *buffer, int size)
{
    u8 *to = mData + mPos;
    const u8 *from = (const u8 *)buffer;
    mPos += size;
    COPY_SMALL(to, from, size);
    return size;
}

EMemoryWriteStream::~EMemoryWriteStream()
{
    mBlocks.FreeAll();
}

// Fills the last block and adds more when the data does not fit, one byte at a time; a write that
// fits is a single copy. Returns what it wrote, less than asked when the heap ran out.
int EMemoryWriteStream::Write(const void *buffer, int size)
{
    if (size == 0)
        return 0;
    if ((u32)(mBlocks.GetCount() * kBlockSize) < mPos + size) {
        int written = 0;
        u8 *block;
        if (mPos)
            block = mBlocks[mBlocks.GetCount() - 1];
        else
            block = 0;
        for (int i = 0; i < size; i++) {
            int offset = mPos % kBlockSize;
            if (offset == 0) {
                block = (u8 *)MainHeap()->MallocWrapper(kBlockSize, 0);
                if (!block)
                    return written;
                mBlocks.Add(block);
            }
            block[offset] = ((const u8 *)buffer)[i];
            written++;
            mPos++;
        }
    } else {
        u8 *to = mBlocks[mBlocks.GetCount() - 1] + mPos % kBlockSize;
        const u8 *from = (const u8 *)buffer;
        mPos += size;
        COPY_SMALL(to, from, size);
    }
    return size;
}
