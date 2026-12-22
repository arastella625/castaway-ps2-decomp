// The game calls CTilePt's out-of-line copies from here.
#define CTILEPT_DECLARE_ONLY
#include "game/simulator/core/FixedWorld.h"

// Wii: ClampToGrid, inlined on PS2: the nearest tile on the grid.
inline void cFixedWorld::ClampToGrid(CTilePt &tile) const
{
    if (tile.mX < 0)
        tile.SetX(0);
    else if (tile.mX >= mXSize)
        tile.SetX(mXSize - 1);
    if (tile.mY < 0)
        tile.SetY(0);
    else if (tile.mY >= mYSize)
        tile.SetY(mYSize - 1);
}

FloorPattern cFixedWorld::GetFloor(const CTilePt &tile)
{
    CTilePt clamped(tile);
    ClampToGrid(clamped);
    return (FloorPattern)(*mFloors)(clamped);
}
