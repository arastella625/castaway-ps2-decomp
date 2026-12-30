#ifndef GAME_SIMULATOR_CORE_CCOLLISIONGRID_H
#define GAME_SIMULATOR_CORE_CCOLLISIONGRID_H

#include "common/eastl.h"
#include "common/types.h"

class IRect;
class PenaltyRect;
class FTilePt;

// Wii: CCollisionGrid, the lot cut into square buckets, each with the rectangles that touch it.
// Field names ours.
class CCollisionGrid {
public:
    struct CBucket {
        eastl::vector<PenaltyRect *, eastl::allocator> mRects; // 0x00

        CBucket() : mRects(eastl::allocator(0)) {}
    };

    int mBucketSize;   // 0x00
    int mGridSize;     // 0x04
    int mBucketCount;  // 0x08  along a side
    CBucket *mBuckets; // 0x0c
    int mInitialized;  // 0x10  a byte on Wii, set by Initialize

    CCollisionGrid();  // 0x247058
    ~CCollisionGrid(); // 0x247098
    void Initialize(int bucketSize, int gridSize); // 0x1EC820
    void ClearAllBuckets();                        // 0x1EC940
    void AddRectsToBuckets(const eastl::vector<PenaltyRect, eastl::allocator> &rects); // 0x1ECA50
    bool PointIsWithinImpassableRect(const FTilePt &point); // 0x247168
    // A wall if there is one, else the last other rectangle found.
    const PenaltyRect *GetIntersectingRect(const IRect *rect); // 0x1ECBE8
    // A place off the grid counts as its last bucket.
    int GetBucketIndex(int x, int y)
    {
        int index = x * mBucketCount + y;
        int count = mBucketCount * mBucketCount;
        if (index < 0 || index >= count)
            index = count - 1;
        return index;
    }
    CBucket *GetBucket(int x, int y) { return &mBuckets[GetBucketIndex(x, y)]; }
};

#endif
