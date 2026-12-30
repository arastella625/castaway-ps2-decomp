#define CTILEPT_DECLARE_ONLY
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"

void TileWalls::GetAdjacentTile(int segment, CTilePt *tile)
{
    switch (segment) {
    case 1:
        *tile += CTilePt((eCTilePtDir)2, 0);
        break;
    case 2:
        *tile += CTilePt((eCTilePtDir)0, 0);
        break;
    case 4:
        *tile += CTilePt((eCTilePtDir)3, 0);
        break;
    case 8:
        *tile += CTilePt((eCTilePtDir)1, 0);
        break;
    case 0x10:
    case 0x20:
        break;
    }
}
