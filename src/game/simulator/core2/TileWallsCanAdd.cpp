#include "game/simulator/core/FixedWorld.h"

// Whether a wall can go on the segment: a diagonal needs the tile to itself, and each side can
// be blocked. The blocked sides are kept unrotated.
int TileWalls::CanAdd(int segment) const
{
    IsSingleWall(segment);
    int segments = segment | mSegments;
    if ((segments & 0x10) && segments != 0x10)
        return 0;
    if ((segments & 0x20) && segments != 0x20)
        return 0;
    if (mBlocked8 || mBlocked4 || mBlocked1 || mBlocked2) {
        int turns = 0;
        if (mRotation)
            turns = 4 - mRotation;
        int side = turns ? RotateSegment(segment, turns) : segment;
        switch (side) {
        case 8:
            return !mBlocked8;
        case 4:
            return !mBlocked4;
        case 1:
            return !mBlocked1;
        case 2:
            return !mBlocked2;
        }
    }
    return 1;
}
