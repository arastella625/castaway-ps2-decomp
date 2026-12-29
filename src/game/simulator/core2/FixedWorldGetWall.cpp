#define TILEWALLS_INLINE
#include "game/simulator/core/FixedWorld.h"

inline TileWalls::TileWalls(const TileWallStorage &storage, bool blocked1, bool blocked2, bool blocked8,
                            bool blocked4)
{
    mSegments = storage.mWalls;
    mPlacements = storage.mPlacements;
    mStyles[0] = storage.mStyles[0];
    mStyles[1] = storage.mStyles[1];
    mStyles[4] = storage.mStyles[1];
    mStyles[5] = storage.mStyles[1];
    mPatterns[0] = storage.mPatterns[0];
    mPatterns[1] = storage.mPatterns[1];
    mPatterns[2] = storage.mPatterns[3];
    mPatterns[3] = storage.mPatterns[2];
    if (mSegments & 0x10) {
        mPatterns[4] = storage.mPatterns[2];
        mPatterns[5] = storage.mPatterns[3];
    } else {
        mPatterns[4] = mPatterns[5] = 0;
    }
    if (mSegments & 0x20) {
        mPatterns[6] = storage.mPatterns[2];
        mPatterns[7] = storage.mPatterns[3];
    } else {
        mPatterns[6] = mPatterns[7] = 0;
    }
    mRotation = 0;
    mBlocked1 = blocked1;
    mBlocked2 = blocked2;
    mBlocked8 = blocked8;
    mBlocked4 = blocked4;
}

// The walls round a tile. Storage has only two of the four sides; the other two are the next
// tiles' own. Off the grid there are none.
TileWalls cFixedWorld::GetWall(const CTilePt &tile)
{
    int x = tile.GetXOutOfLine();
    int y = tile.GetYOutOfLine();
    if (!mWalls)
        return TileWalls();
    if (mXSize != mWalls->GetXSize() || mYSize != mWalls->GetYSize())
        return TileWalls();
    if (!(x >= 0 && x <= mWalls->GetXSize() - 1) || !(y >= 0 && y <= mWalls->GetYSize() - 1))
        return TileWalls();
    TileWalls walls((*mWalls)[x][y], x > 0 ? (*mWalls)[x - 1][y].HasDiagonal() : false,
                    y > 0 ? (*mWalls)[x][y - 1].HasDiagonal() : false,
                    y < mYSize - 1 ? (*mWalls)[x][y + 1].HasDiagonal() : false,
                    x < mXSize - 1 ? (*mWalls)[x + 1][y].HasDiagonal() : false);
    if (y < mYSize - 1 && ((*mWalls)[x][y + 1].mWalls & 2)) {
        walls.SetStyle((*mWalls)[x][y + 1].mStyles[1], 8);
        walls.SetPlacement(((*mWalls)[x][y + 1].mPlacements >> 2) & 3, 8);
    }
    if (x < mXSize - 1 && ((*mWalls)[x + 1][y].mWalls & 1)) {
        walls.SetStyle((*mWalls)[x + 1][y].mStyles[0], 4);
        walls.SetPlacement((*mWalls)[x + 1][y].mPlacements & 3, 4);
    }
    return walls;
}
