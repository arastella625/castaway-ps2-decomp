#include "game/simulator/core/FixedWorld.h"

// Wii core2: GetWallBetween(eCTilePtDir), the segment between a tile and its neighbour in a
// direction; 0 for none.
int TileWalls::GetWallBetween(int dir)
{
    switch (dir) {
    case 0:
        return 2;
    case 1:
        return 8;
    case 2:
        return 1;
    case 3:
        return 4;
    case 4:
    case 5:
        return 0x10;
    case 6:
    case 7:
        return 0x20;
    }
    return 0;
}
