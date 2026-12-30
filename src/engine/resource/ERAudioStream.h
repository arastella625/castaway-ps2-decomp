#ifndef ENGINE_RESOURCE_ERAUDIOSTREAM_H
#define ENGINE_RESOURCE_ERAUDIOSTREAM_H

#pragma interface

#include "base/core/EFile.h"
#include "game/level/EResource.h"

// Wii: ERAudioStream, where a streamed sound lies in its file. PS2 vtable 0x501F00.
class ERAudioStream : public EResource {
public:
    EFile *mFile; // 0x14
    u32 mStart;   // 0x18
    u32 mEnd;     // 0x1C  the last byte

    ERAudioStream(EFile *file, u32 start, u32 end) : mFile(file), mStart(start), mEnd(end) {}
    virtual ~ERAudioStream(); // 0x414320
    static void operator delete(void *block); // 0x414378
};

#endif
