#include "game/simulator/core/FixedWorld.h"

#include "common/EGlobal.h"
#include "game/animation/SAnimator2.h"
#include "game/simulator/core/_c2DArray.h"

// cFixedWorld: the lot's tile grids. In the Wii order, from OutOfGrid to GetWallStorage.

cFixedWorld::~cFixedWorld()
{
    DeleteArrays();
}

// The grids are _c2DArrays, of which cArray and TileFlagGrid show only the fields. The type is 'Arry'. A failed floor
// write stops the rest; a failed wall write doesn't.
int cFixedWorld::Save(iResFile *file, int version)
{
    int error = ((_c2DArray *)mFloors)->WriteToDisk(file, 0x41727279, kExtFloorRsrcID, true);
    if (error)
        return error;
    ((_c2DArray *)mWalls)->WriteToDisk(file, 0x41727279, kExtWallRsrcID, true);
    return ((_c2DArray *)mFlags)->WriteToDisk(file, 0x41727279, kFlagLayrerRsrcID, true);
}

// Wii: OutOfGrid. Unlike OutOfBounds, the edge row and column are in.
int cFixedWorld::OutOfGrid(const CTilePt &tile) const
{
    if (tile.mX < 0 || tile.mX >= mXSize || tile.mY < 0 || tile.mY >= mYSize)
        return 1;
    return 0;
}

// Wii: OutOfBuildingBounds, the same as OutOfBounds with a border of two.
// NON_MATCHING: 4 of 20 words. The game loads both sizes first and subtracts y's 2 into a new
// register before the first test, x's in place in its delay slot; ours does x first. Tried:
// the subtractions in the condition, both limits as locals in either order, in-place
// subtraction in either order, a local copy of x, a constant border.
#ifdef NON_MATCHING
int cFixedWorld::OutOfBuildingBounds(const CTilePt &tile, bool) const
{
    int maxY = mYSize;
    int maxX = mXSize;
    maxX -= 2;
    maxY -= 2;
    if (tile.mX < 2 || tile.mX >= maxX || tile.mY < 2 || tile.mY >= maxY)
        return 1;
    return 0;
}
#endif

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

// Wii: CommitWallChanges. The Wii keeps GetHouse and SetWallArrayDirty as calls.
void cFixedWorld::CommitWallChanges()
{
    ComputeRooms(0);
    _globals.RecalcHouse();
    GetHouse()->ComputeAndStoreLotData();
    SAnimator2::SetWallArrayDirty();
}

int TileWalls::RotateDiagonal(DiagonalSideSelector side, int rotation)
{
    return sRotateDiagonalLookup[rotation][side];
}
