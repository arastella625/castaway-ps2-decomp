#include "game/simulator/core/FixedWorld.h"

#include "common/EGlobal.h"

// cFixedWorld: the lot's tile grids. In the Wii order, from OutOfGrid to GetWallStorage.

// Wii: OutOfGrid. Unlike OutOfBounds, the edge row and column are in.
int cFixedWorld::OutOfGrid(const CTilePt &tile) const
{
    if (tile.mX < 0 || tile.mX >= mXSize || tile.mY < 0 || tile.mY >= mYSize)
        return 1;
    return 0;
}

int cFixedWorld::GetXSize() const
{
    return mXSize;
}

int cFixedWorld::GetYSize() const
{
    return mYSize;
}

int cFixedWorld::GetMaxSize() const
{
    return 0x40;
}

FloorPattern cFixedWorld::SetFloor(const CTilePt &tile, FloorPattern floor)
{
    FloorPattern old = (FloorPattern)(*mFloors)(tile);
    if (old == floor)
        return old;
    (*mFloors)(tile) = floor;
    return old;
}

// Wii: GetRoom. 0 before the room grid exists and off the grid.
u16 cFixedWorld::GetRoom(const CTilePt &tile)
{
    if (!mRooms)
        return 0;
    if (tile.GetXOutOfLine() < 0 || tile.GetXOutOfLine() >= mRooms->GetXSize()
        || tile.GetYOutOfLine() < 0 || tile.GetYOutOfLine() >= mRooms->GetYSize())
        return 0;
    return (*mRooms)(tile);
}

void cFixedWorld::SetRoom(const CTilePt &tile, u16 room)
{
    (*mRooms)(tile) = room;
}

// Wii: IsOutside, bit 2 of the tile's flags.
int cFixedWorld::IsOutside(const CTilePt &tile)
{
    return (GetFlags(tile) >> 2) & 1;
}

int cFixedWorld::HasWalls(const CTilePt &tile)
{
    return (*mWalls)(tile).mWalls != 0;
}

TileWallStorage *cFixedWorld::GetWallStorage(const CTilePt &tile)
{
    return &(*mWalls)(tile);
}

// Wii: MayEditTile. Anything goes while EGlobal 0x414 is set; otherwise not a tile with
// flag bit 5.
int cFixedWorld::MayEditTile(const CTilePt &tile) const
{
    if (Globs::pEORGlobals->field_0x414)
        return 1;
    return !((GetFlags(tile) >> 5) & 1);
}
