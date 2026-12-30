#ifndef GAME_SIMULATOR_CORE_INFLUENCEMAP_H
#define GAME_SIMULATOR_CORE_INFLUENCEMAP_H

#include "common/eastl.h"
#include "common/types.h"

class cXObject;

// Wii: InfluenceMap, what Sims find interesting near them: for each tile, the objects around it.
class InfluenceMap {
public:
    typedef eastl::vector<cXObject *, eastl::allocator> ObjectList;

    int mXSize;          // 0x0  GetObjectList returns null outside the two
    int mYSize;          // 0x4
    ObjectList *mLists;  // 0x8  mXSize rows of mYSize

    ~InfluenceMap();                       // 0x34BFE0
    void AddObjectToMap(cXObject *object); // 0x32EEA0
    void RemoveAll();                      // 0x34C0B0
    ObjectList *GetObjectList(int x, int y); // 0x34C148  Wii's name
};

#endif
