#ifndef GAME_SIMULATOR_CORE2_HANDLENODE_H
#define GAME_SIMULATOR_CORE2_HANDLENODE_H

#include "common/types.h"
#include "game/simulator/core2/TreeStack.h"

namespace Memory {

// Wii: Memory::HandleNode, a handle to a block of loaded resource data. Only what HFree reads.
class HandleNode {
public:
    u8 pad_0x0[0x4];
    void *mData;    // 0x04  freed with the node when mOwnsData is set
    int mOwnsData;  // 0x08  a word on PS2 (lw), a byte on Wii (lbz)
};

// Wii: Memory::HFree, a function there; PS2 inlines it (iResFile::Release). The Wii body then
// checks Memory::Error, which PS2 does not have.
inline void HFree(HandleNode *node)
{
    if (node) {
        if (node->mOwnsData)
            MainHeap()->Free(node->mData);
        MainHeap()->Free(node);
    }
}

} // namespace Memory

#endif
