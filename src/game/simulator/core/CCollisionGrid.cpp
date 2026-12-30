#include "game/simulator/core/CCollisionGrid.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/utility/IRect.h"

extern int g_CollisionBucketSize; // 0x49249C
extern int g_CollisionGridSize;   // 0x4924A0

CCollisionGrid::CCollisionGrid()
    : mBucketSize(g_CollisionBucketSize), mGridSize(g_CollisionGridSize), mBucketCount(0),
      mBuckets(0), mInitialized(0)
{
    mBucketCount = mGridSize / mBucketSize;
}

CCollisionGrid::~CCollisionGrid()
{
    if (mBuckets) {
        delete[] mBuckets;
        mBuckets = 0;
    }
}

void CCollisionGrid::Initialize(int bucketSize, int gridSize)
{
    mBucketSize = bucketSize;
    mGridSize = gridSize;
    if (mBuckets) {
        delete[] mBuckets;
        mBuckets = 0;
    }
    mBucketCount = mGridSize / mBucketSize;
    mBuckets = new CBucket[(mBucketCount + 1) * (mBucketCount + 1)];
    mInitialized = 1;
}

void CCollisionGrid::ClearAllBuckets()
{
    if (mBuckets) {
        for (int x = 0; x < mBucketCount; x++) {
            for (int y = 0; y < mBucketCount; y++) {
                CBucket *bucket = &mBuckets[x * mBucketCount + y];
                bucket->mRects.clear();
            }
        }
    }
}

// 11 of 102 words differ: the game divides the left edge first and this divides the right one
// first; written left first, the loop pointer lands in a0 instead of a1 (24 words). Tried every
// order of the four divisions, the clamps beside them, a local for the bucket size.
#ifdef NON_MATCHING
void CCollisionGrid::AddRectsToBuckets(
    const eastl::vector<PenaltyRect, eastl::allocator> &rects)
{
    PenaltyRect *rect = 0;
    for (const PenaltyRect *i = rects.begin(); i != rects.end(); ++i) {
        rect = (PenaltyRect *)i;
        int right = rect->mRight / mBucketSize;
        int left = rect->mLeft / mBucketSize;
        int top = rect->mTop / mBucketSize;
        int bottom = rect->mBottom / mBucketSize;
        if (left < 0)
            left = 0;
        if (right < 0)
            right = 0;
        if (top < 0)
            top = 0;
        if (bottom < 0)
            bottom = 0;
        for (int x = left; x <= right; x++) {
            for (int y = top; y <= bottom; y++)
                mBuckets[GetBucketIndex(x, y)].mRects.push_back(rect);
        }
    }
}
#endif

const PenaltyRect *CCollisionGrid::GetIntersectingRect(const IRect *rect)
{
    int left = rect->mLeft / mBucketSize;
    int right = rect->mRight / mBucketSize;
    int top = rect->mTop / mBucketSize;
    int bottom = rect->mBottom / mBucketSize;
    if (left < 0)
        left = 0;
    if (right < 0)
        right = 0;
    if (top < 0)
        top = 0;
    if (bottom < 0)
        bottom = 0;
    const PenaltyRect *found = 0;
    for (int x = left; x <= right; x++) {
        for (int y = top; y <= bottom; y++) {
            CBucket *bucket = GetBucket(x, y);
            for (PenaltyRect **i = bucket->mRects.begin(); i != bucket->mRects.end(); ++i) {
                PenaltyRect *other = *i;
                if (rect->mTop < other->mBottom && rect->mBottom > other->mTop &&
                    rect->mLeft < other->mRight && rect->mRight > other->mLeft) {
                    if (other->mPenalty == 0x7fffffff)
                        return other;
                    found = other;
                }
            }
        }
    }
    return found;
}

bool CCollisionGrid::PointIsWithinImpassableRect(const FTilePt &point)
{
    int x = point.mX;
    int y = point.mY;
    if (x < 0 || y < 0)
        return true;
    int index = x / mBucketSize * mBucketCount + y / mBucketSize;
    if (index >= mBucketCount * mBucketCount)
        return true;
    CBucket *bucket = &mBuckets[index];
    for (PenaltyRect **i = bucket->mRects.begin(); i != bucket->mRects.end(); ++i) {
        PenaltyRect *rect = *i;
        if (y < rect->mBottom && y >= rect->mTop && x >= rect->mLeft && x < rect->mRight &&
            rect->mPenalty == 0x7fffffff)
            return true;
    }
    return false;
}
