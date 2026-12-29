#include "game/EIWallPartEndCaps.h"

int _kTopRightWallsEndCapTest(const CTilePt &tile, const TileWalls &walls, int segment, int side)
{
    cFixedWorld *world = GetFixedWorld();
    u8 caps = 0;
    CTilePt tile1 = tile + CTilePt::sDirections[0];
    TileWalls walls1 = world->GetWall(tile1);
    CTilePt tile2 = tile + CTilePt::sDirections[3];
    TileWalls walls2 = world->GetWall(tile2);
    CTilePt tile3 = tile + CTilePt::sDirections[4];
    TileWalls walls3 = world->GetWall(tile3);
    CTilePt tile4 = tile + CTilePt::sDirections[6];
    TileWalls walls4 = world->GetWall(tile4);
    bool open = !walls.HasWallNotFence(4) && !walls2.HasWallNotFence(0x20)
                && !walls4.HasWallNotFence(0x10) && !walls2.HasWallNotFence(2);
    if (open) {
        if (walls1.HasWallNotFence(4))
            caps |= 1;
        else
            caps |= 4;
    }
    tile2 = tile + CTilePt::sDirections[2];
    walls2 = world->GetWall(tile2);
    open = !walls.HasWallNotFence(1) && !walls3.HasWallNotFence(0x20)
                && !walls2.HasWallNotFence(0x10) && !walls2.HasWallNotFence(2);
    if (open) {
        if (walls1.HasWallNotFence(1))
            caps |= 2;
        else
            caps |= 8;
    }
    return EIWallPart::GetWallType(caps);
}
