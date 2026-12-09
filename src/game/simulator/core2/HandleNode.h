#ifndef GAME_SIMULATOR_CORE2_HANDLENODE_H
#define GAME_SIMULATOR_CORE2_HANDLENODE_H

#include "common/types.h"
#include "game/simulator/core2/TreeStack.h"

namespace Memory {

// Wii: Memory::HandleNode, a handle to a block of loaded resource data. Only what HFree reads.
class HandleNode {
public:
    int mSize;      // 0x00  what HAlloc was asked for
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

// Wii: Memory::HGetSize, inlined on PS2 (NghResFile::Add).
inline int HGetSize(HandleNode *node)
{
    return node ? node->mSize : 0;
}

// Wii: Memory::HAlloc, a function there; PS2 inlines it (IFFBehaviorTree::SaveDataByID) and
// has no Memory::Error to check after it.
inline HandleNode *HAlloc(int size)
{
    HandleNode *node = (HandleNode *)MainHeap()->MallocWrapper(sizeof(HandleNode), 0);
    node->mSize = size;
    node->mData = size ? MainHeap()->MallocWrapper(size, 0) : 0;
    node->mOwnsData = 1;
    return node;
}

} // namespace Memory

#endif
