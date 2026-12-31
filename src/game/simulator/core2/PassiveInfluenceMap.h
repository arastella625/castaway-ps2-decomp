#ifndef GAME_SIMULATOR_CORE2_PASSIVEINFLUENCEMAP_H
#define GAME_SIMULATOR_CORE2_PASSIVEINFLUENCEMAP_H

#include "common/eastl.h"
#include "common/types.h"

class PassiveInfluenceItem;
class cXPerson;
class PassiveInfluenceObject;
class PassiveInfluenceTarget;

// Wii: PassiveInfluenceMap, which influences reach each tile. Field names ours.
class PassiveInfluenceMap {
public:
    typedef eastl::vector<PassiveInfluenceItem *, eastl::allocator> ItemVector;

    int mXSize;         // 0x00
    int mYSize;         // 0x04
    ItemVector *mTiles; // 0x08  by x, then y

    static PassiveInfluenceMap *s_passiveInfluenceMap; // 0x4922E4  Wii's name

    ItemVector &At(int x, int y) { return mTiles[x * mYSize + y]; }
    // Wii's name. Null off the map.
    ItemVector *GetListForTile(int x, int y)
    {
        if (x < 0 || y < 0 || x >= mXSize || y >= mYSize)
            return 0;
        return &mTiles[x * mYSize + y];
    }
    void AddItemToMap(PassiveInfluenceItem *item);          // 0x1A00B8  Wii's names, all
    void RemoveItemFromMap(PassiveInfluenceItem *item);     // 0x1A01E0
    void CalculateAffectedArea(PassiveInfluenceItem *item); // 0x1A2CA8
    // Wii: FilledArc, eighths of a circle round a tile. Names of the parameters ours.
    void FilledArc(int eighths, int distance, int angle, int x, int y, PassiveInfluenceItem *item); // 0x1A2888
    void FilledArc_Line(int x0, int x1, int y, PassiveInfluenceItem *item); // 0x1A26F0
    class PassiveInfluencePerson *NotifySimulator(cXPerson *person, int x, int y); // 0x1DB370
    void EmptyMap();                                        // 0x1A0380
    PassiveInfluenceMap(int xSize, int ySize)
    {
        mXSize = xSize;
        mYSize = ySize;
        mTiles = new ItemVector[xSize * ySize];
        s_passiveInfluenceMap = this;
    }
    ~PassiveInfluenceMap()
    {
        EmptyMap();
        delete[] mTiles;
        mTiles = 0;
        s_passiveInfluenceMap = 0;
    }
    int CheckObjectInfluence(PassiveInfluenceTarget *target); // 0x1A0498
    void CalculateTargetArea(PassiveInfluenceItem *item); // 0x1DB3D8
    // 0x1A0698. 1 when the target's passive influence tree returned true.
    int ApplyInfluence(PassiveInfluenceObject *object, PassiveInfluenceTarget *target);
};

#endif
