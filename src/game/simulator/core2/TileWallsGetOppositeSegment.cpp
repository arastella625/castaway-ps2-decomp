#include "game/simulator/core/FixedWorld.h"

// Wii core2: GetOppositeSegment(TileWallsSegment). The sides swap with the opposite side; a
// diagonal is its own opposite.
int TileWalls::GetOppositeSegment(int segment)
{
    switch (segment) {
    case 1:
        return 4;
    case 2:
        return 8;
    case 4:
        return 1;
    case 8:
        return 2;
    case 0x10:
    case 0x20:
        return segment;
    }
    return 0;
}
