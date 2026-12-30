#include "game/EIWallPartEndCaps.h"

int _kBottomRightWallsEndCapTest(const CTilePt &tile, const TileWalls &walls, int segment, int side)
{
    cFixedWorld *world = GetFixedWorld();
    u8 caps = 0;
    CTilePt tile1 = tile + CTilePt::sDirections[3];
    TileWalls walls1 = world->GetWall(tile1);
    CTilePt tile2 = tile + CTilePt::sDirections[0];
    TileWalls walls2 = world->GetWall(tile2);
    CTilePt tile3 = tile + CTilePt::sDirections[5];
    TileWalls walls3 = world->GetWall(tile3);
    CTilePt tile4 = tile + CTilePt::sDirections[6];
    TileWalls walls4 = world->GetWall(tile4);
    bool open = !walls.HasWallNotFence(2) && !walls2.HasWallNotFence(0x20)
                && !walls4.HasWallNotFence(0x10) && !walls2.HasWallNotFence(4);
    if (open) {
        if (walls1.HasWallNotFence(2))
            caps |= 2;
        else
            caps |= 8;
    }
    tile2 = tile + CTilePt::sDirections[1];
    walls2 = world->GetWall(tile2);
    open = !walls.HasWallNotFence(8) && !walls3.HasWallNotFence(0x20)
                && !walls2.HasWallNotFence(0x10) && !walls2.HasWallNotFence(4);
    if (open) {
        if (walls1.HasWallNotFence(8))
            caps |= 1;
        else
            caps |= 4;
    }
    return EIWallPart::GetWallType(caps);
}
