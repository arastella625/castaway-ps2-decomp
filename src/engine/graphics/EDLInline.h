#ifndef ENGINE_GRAPHICS_EDLINLINE_H
#define ENGINE_GRAPHICS_EDLINLINE_H

// EDL's constructor and operator new as inlines, for EGraphics::AllocDL, which inlines both.
// engine/graphics/EDL.cpp keeps the out-of-line copies and does not include this.
#include "engine/graphics/EDL.h"

inline EDL::EDL(int blockSize) : mAllocs(blockSize), mEntryAllocs(blockSize)
{
    mEntries = 0;
    field_0x50 = 0;
    mVertexCount = 0;
    field_0x5c = 0;
    field_0x58 = 0;
    field_0x68 = 0;
    field_0x60 = -1;
    field_0x64 = -1;
    mAllocs.SetAllocHeap(MainHeap());
    mEntryAllocs.SetAllocHeap(MainHeap());
    mTerminated = false;
}

inline void *EDL::operator new(unsigned int size)
{
    void *block = g_poolDL.AllocLocked();
    if (block)
        return block;
    return MainHeap()->MallocWrapper(size, 0);
}

#endif
