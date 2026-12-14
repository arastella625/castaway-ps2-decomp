#include "game/simulator/core/FixedWorld.h"

// Wii: IsFenceStyle(WallStyle), a function there and inlined in both fence tests here. The
// style numbers are the fences'; what each looks like is open.
static inline bool IsFenceStyle(int style)
{
    return style == 2 || style == 0xc || style == 0xd || style == 0xe || style == 0x10;
}

// Every bit of the segment is set. The game computes it as (~mSegments & segment) == 0.
int TileWalls::HasWall(int segment) const
{
    return (mSegments & segment) == segment;
}

int TileWalls::HasWall() const
{
    return mSegments != 0;
}

bool TileWalls::HasWallNotFence(int segment) const
{
    if ((mSegments & segment) == segment)
        return !IsFenceStyle(GetStyle(segment));
    return false;
}

bool TileWalls::HasFenceNotWall(int segment) const
{
    if ((mSegments & segment) == segment)
        return IsFenceStyle(GetStyle(segment));
    return false;
}

int TileWalls::HasDiagonal() const
{
    return (mSegments & 0x30) != 0;
}
