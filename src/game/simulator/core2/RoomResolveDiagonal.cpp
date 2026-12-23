// The game calls CTilePt's and the tree iterator's members here.
#define CTILEPT_DECLARE_ONLY
#define EASTL_TREE_ITERATOR_OUT_OF_LINE
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Lot.h"

// Wii: DiagonalNode, one side of a tile that a diagonal wall splits. Field names ours.
struct DiagonalNode {
    u16 mRoom;  // 0x00
    int mSides; // 0x04  Wii: Room::Sides
};

typedef eastl::map<CTilePt, eastl::pair<DiagonalNode, DiagonalNode>, eastl::less<CTilePt>, eastl::allocator>
    DiagonalMap;

static inline DiagonalMap &DiagonalsOf(RoomManager *manager)
{
    return *(DiagonalMap *)&manager->mDiagonals;
}

// GetRoom, inlined.
inline Room *RoomManager::GetRoomInline(u16 id)
{
    if (VALIDROOMID(id)) {
        RoomMapIterator it = mRooms.find(id);
        if (it != mRooms.end())
            return (*it).second;
    }
    return 0;
}

// The rooms on both sides of a tile's diagonal wall, with the side of each. A tile without one is in
// one room, and the result is 0.
int RoomManager::ResolveDiagonal(const CTilePt &tile, Room **a, Room **b, int *sideA, int *sideB)
{
    DiagonalMap::iterator it;
    it = DiagonalsOf(this).find(tile);
    if (it == DiagonalsOf(this).end()) {
        *b = *a = GetRoomInline(GetFixedWorld()->GetRoom(tile));
        *sideA = 0;
        *sideB = 0;
        return 0;
    } else {
        DiagonalMap::value_type rooms = *it;
        *a = GetRoomInline(rooms.second.first.mRoom);
        *sideA = rooms.second.first.mSides;
        if (VALIDROOMID(rooms.second.second.mRoom)) {
            *b = GetRoomInline(rooms.second.second.mRoom);
            *sideB = rooms.second.second.mSides;
        } else {
            *b = *a;
            *sideA = 0;
            *sideB = 0;
        }
        return 1;
    }
}
