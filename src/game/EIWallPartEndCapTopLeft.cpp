#include "game/EIWallPartEndCaps.h"

int _kTopLeftWallsEndCapTest(const CTilePt &tile, const TileWalls &walls, int segment, int side)
{
    cFixedWorld *world = GetFixedWorld();
    u8 caps = 0;
    CTilePt tile1 = tile + CTilePt::sDirections[2];
    TileWalls walls1 = world->GetWall(tile1);
    CTilePt tile2 = tile + CTilePt::sDirections[4];
    TileWalls walls2 = world->GetWall(tile2);
    CTilePt tile3 = tile + CTilePt::sDirections[7];
    TileWalls walls3 = world->GetWall(tile3);
    CTilePt tile4 = tile + CTilePt::sDirections[0];
    TileWalls walls4 = world->GetWall(tile4);
    bool open = !walls.HasWallNotFence(2) && !walls4.HasWallNotFence(1)
                && !walls2.HasWallNotFence(0x20) && !walls4.HasWallNotFence(0x10);
    if (open) {
        if (walls1.HasWallNotFence(2))
            caps |= 1;
        else
            caps |= 4;
    }
    tile4 = tile + CTilePt::sDirections[1];
    walls4 = world->GetWall(tile4);
    open = !walls.HasWallNotFence(8) && !walls4.HasWallNotFence(1)
                && !walls4.HasWallNotFence(0x20) && !walls3.HasWallNotFence(0x10);
    if (open) {
        if (walls1.HasWallNotFence(8))
            caps |= 2;
        else
            caps |= 8;
    }
    return EIWallPart::GetWallType(caps);
}
