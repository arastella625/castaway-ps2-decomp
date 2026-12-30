#define CTILEPT_DECLARE_ONLY
#define TILEWALLS_INLINE
#include "game/simulator/core/FixedWorld.h"

#include "game/simulator/core/Lot.h"

// The room a point is in. A tile with a diagonal wall has none of its own (0xFFFB): the room is
// that of the tile next to it, on the point's side of the wall.
int cFixedWorld::ResolveRoomID(const FTilePt &point, int level)
{
    CTilePt tile(point, level);
    if (OutOfBounds(tile))
        return 0xfffb;
    u16 room = GetRoomInline(tile);
    if (room == 0xfffb) {
        TileWalls walls = GetWall(tile);
        CTilePt besideX(tile);
        CTilePt besideY(tile);
        if (walls.mSegments & 0x10) {
            if (point.FracX() < 16 - point.FracY()) {
                besideX.SetX(besideX.GetXOutOfLine() - 1);
                besideY.SetY(besideY.GetYOutOfLine() - 1);
            } else {
                besideX.SetX(besideX.GetXOutOfLine() + 1);
                besideY.SetY(besideY.GetYOutOfLine() + 1);
            }
        } else if (walls.mSegments & 0x20) {
            if (point.FracX() < point.FracY()) {
                besideX.SetX(besideX.GetXOutOfLine() - 1);
                besideY.SetY(besideY.GetYOutOfLine() + 1);
            } else {
                besideX.SetX(besideX.GetXOutOfLine() + 1);
                besideY.SetY(besideY.GetYOutOfLine() - 1);
            }
        }
        if (!OutOfBounds(besideX)) {
            room = GetRoomInline(besideX);
            if (room == 0xfffb && !OutOfBounds(besideY))
                room = GetRoomInline(besideY);
        }
    }
    return room;
}

// The same for a tile alone: the first of a diagonal's two rooms.
int cFixedWorld::GetRoomIdFromPoint(CTilePt &tile)
{
    u16 room = GetRoomInline(tile);
    if (!gRoomManager)
        return 0;
    if (room != 0xfffb)
        return room;
    Room *a;
    Room *b;
    int sideA;
    int sideB;
    gRoomManager->ResolveDiagonal(tile, &a, &b, &sideA, &sideB);
    TileWalls walls = GetWall(tile);
    if (walls.mSegments & 0x20)
        room = a->mID;
    else
        room = a->mID;
    return room;
}
