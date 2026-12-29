#define CTILEPT_DECLARE_ONLY
#define TILEWALLS_INLINE
#include "game/simulator/core/FixedWorld.h"

#include "game/simulator/core/Lot.h"

static inline bool HasWallBit(const TileWalls &walls, int segment)
{
    return (walls.mSegments & segment) == segment;
}

static inline int IsSingleWall(int segment)
{
    return TileWalls::IsSingleWallInline(segment);
}

// Bodies of TileWallsCore2.cpp, which SectWall has inlined.
static inline int First(const TileWalls &walls)
{
    if (walls.mSegments) {
        int segment = 1;
        while (!HasWallBit(walls, segment))
            segment <<= 1;
        IsSingleWall(segment);
        return segment;
    }
    return 0;
}
static inline int Next(const TileWalls &walls, int segment)
{
    IsSingleWall(segment);
    int next = segment;
    do {
        next <<= 1;
    } while ((walls.mSegments & next) != next && next < 0x20);
    if (next >= 0x20)
        return 0;
    return next;
}
static inline int GetStyle(const TileWalls &walls, int segment)
{
    IsSingleWall(segment);
    return walls.mStyles[TileWalls::SegmentToIndex(segment, 0)];
}
// Wii: IsDoorlikeStyle(WallStyle).
static inline int IsDoorStyle(int style)
{
    int door = 0;
    if (style == 3 || style == 5 || style == 6 || style == 0xf || style == 0x17)
        door = 1;
    return door;
}
static inline int IsDoorlikeStyle(int style)
{
    int doorlike = 0;
    if (IsDoorStyle(style) || (u32)(style - 0x11) <= 4)
        doorlike = 1;
    return doorlike;
}

int SectWall(FTileRect *rect, int level)
{
    int minX = rect->mMinX >> 4;
    int maxX = (rect->mMaxX - 1) >> 4;
    int maxY = (rect->mMaxY - 1) >> 4;
    for (int y = rect->mMinY >> 4; y <= maxY; y++) {
        for (int x = minX; x <= maxX; x++) {
            int none = 0;
            CTilePt tile(x, y, level);
            TileWalls walls = GetFixedWorld()->GetWall(tile);
            for (int segment = First(walls); segment != none; segment = Next(walls, segment)) {
                if (IsDoorlikeStyle(GetStyle(walls, segment)))
                    continue;
                int line;
                int from;
                int to;
                switch (segment) {
                case 1:
                    line = tile.GetXOutOfLine() << 4;
                    from = rect->mMinX;
                    to = rect->mMaxX;
                    break;
                case 2:
                    line = tile.GetYOutOfLine() << 4;
                    from = rect->mMinY;
                    to = rect->mMaxY;
                    break;
                case 0x10:
                    line = (tile.GetYOutOfLine() + tile.GetXOutOfLine() + 1) << 4;
                    from = rect->mMaxY + rect->mMaxX;
                    to = rect->mMinY + rect->mMinX;
                    break;
                case 0x20:
                    line = (tile.GetYOutOfLine() - tile.GetXOutOfLine()) << 4;
                    from = rect->mMinY - rect->mMaxX;
                    to = rect->mMaxY - rect->mMinX;
                    break;
                default:
                    continue;
                }
                if ((from < line && to > line) || (from > line && to < line))
                    return 1;
            }
        }
    }
    return 0;
}
