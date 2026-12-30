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

// Wii: Memory::HLock, the block itself.
inline void *HLock(HandleNode *node)
{
    return node->mData;
}

// Wii: Memory::HDuplicate_nodbg, a second handle to the same block, which it doesn't own.
inline HandleNode *HDuplicate(HandleNode *node)
{
    HandleNode *copy = (HandleNode *)MainHeap()->MallocWrapper(sizeof(HandleNode), 0);
    copy->mSize = node ? node->mSize : 0;
    copy->mData = node ? node->mData : 0;
    copy->mOwnsData = 0;
    return copy;
}

// Wii: Memory::HSetSize_nodbg, a new block with as much of the old one as fits.
inline int HSetSize(HandleNode *node, u32 size)
{
    void *data = size ? MainHeap()->MallocWrapper(size, 0) : 0;
    memcpy(data, node->mData, size < (u32)node->mSize ? size : (u32)node->mSize);
    if (node->mOwnsData)
        MainHeap()->Free(node->mData);
    node->mData = data;
    node->mSize = size;
    node->mOwnsData = 1;
    return 0;
}

} // namespace Memory

#endif
