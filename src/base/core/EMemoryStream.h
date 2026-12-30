#ifndef BASE_CORE_EMEMORYSTREAM_H
#define BASE_CORE_EMEMORYSTREAM_H

#pragma interface

#include "base/core/EStream.h"
#include "base/core/TArray.h"

// Wii: EMemoryReadStream, reads from a block of memory. PS2 vtable 0x4FE600.
class EMemoryReadStream : public EStream {
public:
    const u8 *mData; // 0x1c
    int mPos;        // 0x20

    EMemoryReadStream(const u8 *data)
    {
        mData = data;
        mPos = 0;
    }
    virtual ~EMemoryReadStream();                    // 0x3DC220
    virtual int GetPos() const;                      // 0x3DC250
    virtual int Read(void *buffer, int size);        // 0x3DC2B0
    virtual int Write(const void *buffer, int size); // 0x3DC258, writes nothing
};

// Wii: EMemoryBufferWriteStream, writes to a block of memory the caller made big enough: no
// size is kept or checked. PS2 vtable 0x4FE5B8.
class EMemoryBufferWriteStream : public EStream {
public:
    u8 *mData; // 0x1c
    int mPos;  // 0x20

    virtual ~EMemoryBufferWriteStream();             // 0x3DC260
    virtual int GetPos() const;                      // 0x3DC290
    virtual int Read(void *buffer, int size);        // 0x3DC298, reads nothing
    virtual int Write(const void *buffer, int size); // 0x3DC378
};

// Wii: EMemoryWriteStream, grows by blocks of 4 KB from the main heap. PS2 vtable 0x4FE570.
class EMemoryWriteStream : public EStream {
public:
    enum { kBlockSize = 0x1000 };

    u32 mPos;                                       // 0x1c
    TArray<u8 *, TArrayDefaultAllocator> mBlocks; // 0x20

    EMemoryWriteStream()
    {
        mPos = 0;
    }
    u8 GetByte(int i) const { return mBlocks[i / kBlockSize][i & (kBlockSize - 1)]; }
    void SetByte(int i, u8 value) { mBlocks[i / kBlockSize][i & (kBlockSize - 1)] = value; }
    // Everything written so far, in one block from the main heap.
    u8 *CopyData() const
    {
        u8 *data = (u8 *)MainHeap()->MallocWrapper(mPos, 0);
        if (data) {
            for (int i = 0; (u32)i < mPos; i++)
                data[i] = GetByte(i);
        }
        return data;
    }
    virtual ~EMemoryWriteStream();                   // 0x3DC430
    virtual int GetPos() const;                      // 0x3DC2A0
    virtual int Read(void *buffer, int size);        // 0x3DC2A8, reads nothing
    virtual int Write(const void *buffer, int size); // 0x3C8A48
};

#endif
