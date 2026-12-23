#include "game/simulator/core/FixedWorld.h"

// Wii core2: a diagonal with no side given is side 4 of the first and side 1 of the second, as
// in SetPattern.
int TileWalls::GetPattern(int segment, int side) const
{
    IsSingleWallInline(segment);
    if (segment == 0x10 && side == 0)
        side = 4;
    else if (segment == 0x20 && side == 0)
        side = 1;
    return mPatterns[SegmentToIndex(segment, side)];
}
