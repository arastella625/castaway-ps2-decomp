#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Lot.h"

// Wii's name, a static of CollectTileStats there: the two diagonals, each with its two sides.
struct DiagonalSearch {
    int mSegment;
    int mSides[4]; // two are read
};
extern DiagonalSearch segSrch[2]; // 0x4923E0

// Wii's names, functions there.
static inline int IsNormalStyle(int style)
{
    int normal = 0;
    if (style == 1 || style == 7 || style == 8 || style == 9)
        normal = 1;
    return normal;
}
static inline int IsDoorStyle(int style)
{
    int door = 0;
    if (style == 3 || style == 5 || style == 6 || style == 0xf || style == 0x17)
        door = 1;
    return door;
}
static inline int IsWindowStyle(int style)
{
    if (style == 0x16)
        return 1;
    return 0;
}
static inline int IsScoredStyle(int style)
{
    int scored = 0;
    if (IsNormalStyle(style) || IsDoorStyle(style) || IsWindowStyle(style))
        scored = 1;
    return scored;
}

// Counts a tile for the room's score: its area and how much of that has a floor, in half tiles, and
// its walls and how many of those are papered.
void Room::CollectTileStats(const CTilePt &tile)
{
    if (IsOutside()) {
        field_0x54 += 2;
        return;
    }
    TileWalls walls = GetFixedWorld()->GetWall(tile);
    if (walls.HasWall()) {
        if (walls.HasDiagonal()) {
            field_0x54 += 1;
            DiagonalSearch *diagonal = walls.HasWall(segSrch[0].mSegment) ? &segSrch[0] : &segSrch[1];
            int style = walls.GetStyle(diagonal->mSegment);
            bool pattern = false;
            bool floor = false;
            for (int i = 0; i < 2; i++) {
                if (walls.GetPattern(diagonal->mSegment, diagonal->mSides[i]))
                    pattern = true;
                if (walls.GetFloorValue(diagonal->mSides[i]))
                    floor = true;
            }
            if (IsScoredStyle(style)) {
                field_0x7c++;
                if (pattern)
                    field_0x80++;
            }
            if (floor)
                field_0x58 += 1;
        } else {
            field_0x54 += 2;
            if (GetFixedWorld()->GetFloor(tile))
                field_0x58 += 2;
            for (int segment = walls.First(); segment; segment = walls.Next(segment)) {
                if (IsScoredStyle(walls.GetStyle(segment))) {
                    field_0x7c++;
                    if (walls.GetPattern(segment, 0))
                        field_0x80++;
                }
            }
        }
    } else {
        field_0x54 += 2;
        if (GetFixedWorld()->GetFloor(tile))
            field_0x58 += 2;
    }
}
