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

    virtual ~EMemoryWriteStream();                   // 0x3DC430
    virtual int GetPos() const;                      // 0x3DC2A0
    virtual int Read(void *buffer, int size);        // 0x3DC2A8, reads nothing
    virtual int Write(const void *buffer, int size); // 0x3C8A48
};

#endif
