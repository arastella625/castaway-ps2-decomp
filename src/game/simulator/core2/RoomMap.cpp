#include "common/eastl.h"
#include "game/simulator/core/Lot.h"

// The map of rooms by ID, whose functions the game has out of line; find is in RoomMapFind.cpp.
// Its nodes, as EASTL lays them out: the links and the color, then the pair at 0x10.
struct RoomMapNode {
    RoomMapNode *mRight;  // 0x00
    RoomMapNode *mLeft;   // 0x04
    RoomMapNode *mParent; // 0x08
    u32 mColor;           // 0x0c
    RoomMapEntry mValue;  // 0x10
};

RoomMapIterator::RoomMapIterator(void *node)
{
    mpNode = node;
}

RoomMapIterator::RoomMapIterator()
{
    mpNode = 0;
}

RoomMapEntry &RoomMapIterator::operator*() const
{
    return ((RoomMapNode *)mpNode)->mValue;
}

RoomMapIterator &RoomMapIterator::operator++()
{
    mpNode = eastl::RBTreeIncrement((const eastl::rbtree_node_base *)mpNode);
    return *this;
}

RoomMapConstIterator::RoomMapConstIterator()
{
    mpNode = 0;
}

RoomMapConstIterator::RoomMapConstIterator(const RoomMapIterator &other)
{
    mpNode = other.mpNode;
}

RoomMapConstIterator &RoomMapConstIterator::operator++()
{
    mpNode = eastl::RBTreeIncrement((const eastl::rbtree_node_base *)mpNode);
    return *this;
}
