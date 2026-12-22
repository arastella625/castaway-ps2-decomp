// The game calls CTilePt's out-of-line copies from here.
#define CTILEPT_DECLARE_ONLY
#include "game/simulator/core/FixedWorld.h"

#include "common/EGlobal.h"
#include "common/Vector.h"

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

// The floor set's tiles aren't laid out; the word at +0x10 is 9 or 2 for a grass one.
int cFixedWorld::IsGrassAt(const CTilePt &tile)
{
    int floor;
    {
        CTilePt clamped(tile);
        ClampToGrid(clamped);
        floor = (*mFloors)(clamped);
    }
    VECTOR<FloorTile *> *floors = _globals.mFloorSet;
    if (floor < floors->size()) {
        if (((const int *)(*floors)[floor])[4] == 9 || ((const int *)(*floors)[floor])[4] == 2)
            return 1;
        return 0;
    }
    return 0;
}
