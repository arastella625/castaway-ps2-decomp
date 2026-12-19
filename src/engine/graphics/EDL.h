#ifndef ENGINE_GRAPHICS_EDL_H
#define ENGINE_GRAPHICS_EDL_H

#pragma interface

#include "base/core/EAllocGroup.h"
#include "base/core/engine/dependencies/EAHeap.h"

struct EDLEntry;

// Wii: g_poolDL, the pool display lists come from before the main heap.
extern ProtectedAllocPool g_poolDL; // 0x581D20

// Wii: EDL, a display list: the commands an ERC recorded and the memory they point into. The
// PS2 vtable is 0x500F58.
class EDL {
public:
    EAllocGroup mAllocs;      // 0x00  data the entries point at
    EAllocGroup mEntryAllocs; // 0x18  the entries (Wii: ERC::AllocFlushable)
    ENodeList mTextures;      // 0x30  textures it draws with; a 0 marks another list's use
    ENodeList mDisplayLists;  // 0x3C  lists it runs (Wii: ERC::AddDisplayListReference)
    EDLEntry *mEntries;       // 0x48  the first block of entries
    bool mTerminated;         // 0x4C  ERC::Terminate wrote the last entry
    int field_0x50;
    int mVertexCount;         // 0x54
    int field_0x58;
    int field_0x5c;
    int field_0x60;
    int field_0x64;
    int field_0x68;
    int mNumMatrices;         // 0x6C  how many model matrices a caller must have loaded
    // vptr                      0x70

    EDL(int blockSize); // 0x4049C8, and inline in EGraphics::AllocDL
    virtual ~EDL();     // 0x404A90

    void Validate();                          // 0x3F5820
    // Inline in EGraphics::AllocDL, out of line at 0x404B18.
    static void *operator new(unsigned int size)
    {
        void *block = g_poolDL.AllocLocked();
        if (block)
            return block;
        return MainHeap()->MallocWrapper(size, 0);
    }
    static void operator delete(void *block); // 0x404BB8
};
STATIC_ASSERT(EDL_size, sizeof(EDL) == 0x74);

// #pragma implementation in EDL.cpp keeps the out-of-line copy.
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

#endif
