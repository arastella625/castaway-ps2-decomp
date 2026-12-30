#ifndef BASE_CORE_EDISCSTREAMS_H
#define BASE_CORE_EDISCSTREAMS_H

#include "common/types.h"

// What GetInfo returns; only the size is known.
struct EDiscFileInfo {
    u32 pad_0x0[4];
    int mSize; // 0x10
    u32 pad_0x14[3];
};

// PS2 only: the sound streams that read from the disc. Names ours.
struct EDiscStreams {
    bool Init(int a, int b); // 0x42E940
    void WaitForReads();     // 0x439C28  until they are done with the disc
    int Open(const char *name);                                // 0x438DE8  0 if it fails
    void Close(int file);                                      // 0x42EEB8
    EDiscFileInfo GetInfo(int file, bool unknown);             // 0x42F8C8
    u32 GetLSN(int file);                                      // 0x438DC0
    int Read(int file, u32 size, void *buffer, unsigned long position);  // 0x438E88
};
extern EDiscStreams _discStreams; // 0x596E90

#endif
