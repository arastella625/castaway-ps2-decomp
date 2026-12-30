#ifndef GAME_SIMULATOR_CORE_CCOLLISIONGRID_H
#define GAME_SIMULATOR_CORE_CCOLLISIONGRID_H

#include "common/eastl.h"
#include "common/types.h"

class cXObject;

// Wii: CCollisionGrid, the lot cut into square buckets, each with the objects in it. Field names
// ours; the buckets' element type isn't known beyond its size.
class CCollisionGrid {
public:
    struct CBucket {
        eastl::vector<cXObject *, eastl::allocator> mObjects; // 0x00
    };

    int mBucketSize;   // 0x00
    int mGridSize;     // 0x04
    int mBucketCount;  // 0x08  along a side
    CBucket *mBuckets; // 0x0c
    int mInitialized;  // 0x10  a byte on Wii, set by Initialize

    CCollisionGrid();  // 0x247058
    ~CCollisionGrid(); // 0x247098
};

#endif
