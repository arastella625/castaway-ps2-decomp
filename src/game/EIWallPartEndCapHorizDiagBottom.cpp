#include "game/EIWallPartEndCaps.h"

int _kHorizDiagWallskBottomEndCapTest(const CTilePt &tile, const TileWalls &walls, int segment, int side)
{
    cFixedWorld *world = GetFixedWorld();
    u8 caps = 0;
    CTilePt tile1 = tile + CTilePt::sDirections[2];
    TileWalls walls1 = world->GetWall(tile1);
    CTilePt tile2 = tile + CTilePt::sDirections[0];
    TileWalls walls2 = world->GetWall(tile2);
    CTilePt tile3 = tile + CTilePt::sDirections[6];
    TileWalls walls3 = world->GetWall(tile3);
    CTilePt tile4 = tile + CTilePt::sDirections[7];
    TileWalls walls4 = world->GetWall(tile4);
    CTilePt tile5 = tile + CTilePt::sDirections[1];
    TileWalls walls5 = world->GetWall(tile5);
    bool open = !walls4.HasWallNotFence(0x10) && !walls4.HasWallNotFence(4)
                && !walls5.HasWallNotFence(0x20);
    if (open) {
        if (walls1.HasWallNotFence(0x20) || walls4.HasWallNotFence(2))
            caps |= 2;
        else
            caps |= 8;
    }
    tile5 = tile + CTilePt::sDirections[3];
    walls5 = world->GetWall(tile5);
    open = !walls3.HasWallNotFence(0x10) && !walls3.HasWallNotFence(8)
                && !walls5.HasWallNotFence(0x20);
    if (open) {
        if (walls2.HasWallNotFence(0x20) || walls3.HasWallNotFence(1))
            caps |= 1;
        else
            caps |= 4;
    }
    return EIWallPart::GetWallType(caps);
}
