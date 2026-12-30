// The game calls CTilePt's members here.
#define CTILEPT_DECLARE_ONLY
#include "game/simulator/core/FixedWorld.h"

// Wii's name. The wall segments on either side of the edge between two tiles that share one; 0
// when they don't.
int TileWalls::GetWallSegsBetweenTiles(CTilePt *a, CTilePt *b, int &segmentA, int &segmentB)
{
    segmentA = 0;
    segmentB = 0;
    if (a == 0 || b == 0)
        return 0;
    CTilePt offset(*a);
    offset -= *b;
    int direction;
    for (direction = 0; direction < 8; direction++) {
        if (offset == CTilePt::sDirections[direction])
            break;
    }
    if (direction == 8)
        return 0;
    switch (direction) {
    case 3:
        segmentA = 1;
        segmentB = 4;
        break;
    case 1:
        segmentA = 2;
        segmentB = 8;
        break;
    case 2:
        segmentA = 4;
        segmentB = 1;
        break;
    case 0:
        segmentA = 8;
        segmentB = 2;
        break;
    default:
        return 0;
    }
    return 1;
}
