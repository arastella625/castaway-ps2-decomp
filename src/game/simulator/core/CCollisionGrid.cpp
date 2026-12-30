#include "game/simulator/core/CCollisionGrid.h"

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
