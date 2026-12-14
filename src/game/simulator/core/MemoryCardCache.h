#ifndef GAME_SIMULATOR_CORE_MEMORYCARDCACHE_H
#define GAME_SIMULATOR_CORE_MEMORYCARDCACHE_H

#include "common/types.h"

// Wii: MemoryCardCache, a copy of the save data kept in memory (NghResFile owns one at +0x144
// and deletes it). Only what the destructor touches is laid out; the three flags are Wii bytes
// 0x14 to 0x16 and words here, as bools are on PS2.
class MemoryCardCache {
public:
    void *mBuffer;       // 0x00  from the resource heap
    void **mSubsections; // 0x04  DestroySubsectionCache frees each block
    u32 field_0x8;       // 0x08
    u32 field_0xc;       // 0x0c
    u32 field_0x10;      // 0x10
    bool field_0x14;     // 0x14
    bool field_0x18;     // 0x18
    bool field_0x1c;     // 0x1c

    // Wii: the destructor calls Destroy. On PS2 it is inline: NghResFile's destructor calls
    // Destroy (0x2523A8, which the names list has as the destructor), then frees the cache.
    ~MemoryCardCache() { Destroy(); }
    void DestroySubsectionCache(); // 0x252400, Wii's name
    void Destroy();
};

#endif