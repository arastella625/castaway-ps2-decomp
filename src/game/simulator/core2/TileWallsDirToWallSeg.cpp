#include "game/simulator/core/FixedWorld.h"

// Wii core2: DirToWallSeg(eCTilePtDir), the wall segment on a side of the tile; the eight
// directions pair up.
int TileWalls::DirToWallSeg(int dir)
{
    switch (dir) {
    case 0:
    case 1:
        return 1;
    case 2:
    case 3:
        return 2;
    case 4:
    case 5:
        return 0x20;
    case 6:
    case 7:
        return 0x10;
    }
    return 1;
}
