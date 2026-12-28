#ifndef GAME_SIMULATOR_CORE2_DIAGONALMAP_H
#define GAME_SIMULATOR_CORE2_DIAGONALMAP_H

#include "common/eastl.h"
#include "game/simulator/core/CTilePt.h"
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

#endif
