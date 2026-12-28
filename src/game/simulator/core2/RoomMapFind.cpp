#include "game/simulator/core/Lot.h"

// A node of the map of rooms, as EASTL lays it out: the links and the color, then the pair at 0x10.
struct RoomMapNode {
    RoomMapNode *mRight;  // 0x00
    RoomMapNode *mLeft;   // 0x04
    RoomMapNode *mParent; // 0x08
    u32 mColor;           // 0x0c
    RoomMapEntry mValue;  // 0x10
};

// Inline here; the game's other callers reach the copy in RoomMap.cpp.
inline RoomMapIterator::RoomMapIterator(void *node) : mpNode(node)
{
}

// EASTL's find: the lowest node that isn't below the key, if it isn't above it either.
RoomMapIterator RoomMap::find(const u16 &key)
{
    RoomMapNode *current = (RoomMapNode *)mAnchorParent;
    RoomMapNode *lowest = (RoomMapNode *)&mAnchorRight;
    while (current) {
        if (!(current->mValue.first < key)) {
            lowest = current;
            current = current->mLeft;
        } else {
            current = current->mRight;
        }
    }
    if (lowest != (RoomMapNode *)&mAnchorRight && !(key < lowest->mValue.first))
        return RoomMapIterator(lowest);
    return RoomMapIterator(&mAnchorRight);
}
