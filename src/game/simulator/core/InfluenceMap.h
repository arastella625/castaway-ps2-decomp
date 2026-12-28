#ifndef GAME_SIMULATOR_CORE_INFLUENCEMAP_H
#define GAME_SIMULATOR_CORE_INFLUENCEMAP_H

#include "common/eastl.h"
#include "common/types.h"

class cXObject;

// Wii: IObjectList, the objects near one tile. Its body is a vector's; on PS2 GetItems is inlined.
class IObjectList : public eastl::vector<cXObject *, eastl::allocator> {
public:
    // The temporary allocator takes a stack slot in InfluenceMap's constructor.
    IObjectList() : eastl::vector<cXObject *, eastl::allocator>(eastl::allocator()) {}
    void RemoveAll(); // 0x32EB40  Wii's name
    IObjectList *GetItems() { return this; } // Wii: inlined on PS2
};

// Wii: InfluenceMap, what Sims find interesting near them: for each tile, the objects around it.
class InfluenceMap {
public:
    typedef IObjectList ObjectList;

    int mXSize;          // 0x0  GetObjectList returns null outside the two
    int mYSize;          // 0x4
    ObjectList *mLists;  // 0x8  mXSize rows of mYSize

    InfluenceMap(int xSize, int ySize);    // 0x34BF60
    ~InfluenceMap();                       // 0x34BFE0
    void AddObjectToMap(cXObject *object); // 0x32EEA0
    void RemoveAll();                      // 0x34C0B0
    ObjectList *GetObjectList(int x, int y); // 0x34C148  Wii's name
};

#endif
