#ifndef GAME_UI_TARGETS_TSC6_HUTIO_H
#define GAME_UI_TARGETS_TSC6_HUTIO_H

#pragma interface

#include "base/core/ENodeList.h"
#include "common/eastl.h"
#include "game/simulator/core/CTilePt.h"


// Wii: HutRecipe, what a hut is built from. PS2 keeps the vptr last (Wii +0x0), and the fields
// are the Wii's 4 bytes earlier. Its constructor and destructor are inlined or not found yet.
class HutRecipe {
public:
    ENodeList mFloors;       // 0x00  Wii: TNodeList<HRFloorRecord *>
    ENodeList mWalls;        // 0x0c  Wii: TNodeList<HRWallRecord *>
    ENodeList mObjects;      // 0x18  Wii: TNodeList<HRObjectRecord *>
    ENodeList mObjectFloors; // 0x24  Wii: TNodeList<HRObjectFloorRecord *>
    eastl::vector<CTilePt, eastl::allocator> mTiles; // 0x30  the tiles it covers
    bool mInitialized;       // 0x40  Wii: IsInitialized
    int mWidth;              // 0x44  in tiles, x then y
    int mHeight;             // 0x48
    // vptr  0x4c

    // Inlined in HutPlaceManipulator::StartPlacement.
    HutRecipe() : mTiles(eastl::allocator()), mInitialized(false) {}
    virtual ~HutRecipe();
    int IsInitialized() { return mInitialized; } // Wii: a function; inlined on PS2
};
STATIC_ASSERT(HutRecipe_size, sizeof(HutRecipe) == 0x50);

// Wii: HRObjectRecord, an object of a hut. Field names ours.
class HRObjectRecord {
public:
    CTilePt mTile; // 0x0  from the hut's corner
    int mRotation; // 0x4
    int mGUID;     // 0x8
    // vptr  0xc

    // Wii: HRObjectRecord(const CTilePt &, int, int), a function; inlined on PS2.
    HRObjectRecord(const CTilePt &tile, int rotation, int guid)
    {
        mTile = tile;
        mRotation = rotation;
        mGUID = guid;
    }
    virtual ~HRObjectRecord(); // 0x2F9CC8
};

// Wii: HRObjectFloorRecord, a tile that an object of the hut covers.
class HRObjectFloorRecord {
public:
    CTilePt mTile; // 0x0
    // vptr  0x4

    HRObjectFloorRecord(const CTilePt &tile) { mTile = tile; }
    virtual ~HRObjectFloorRecord(); // 0x2F9D20
};

// Wii: HUTIO, which reads a hut's recipe and puts the hut on the lot.
class HUTIO {
public:
    class cXMTObject *mPlacementObject; // 0x0  Wii +0x4, a part for each tile. Name ours.
    cXObject *field_0x4;                // 0x4  Wii +0x8: SetColor shades it with the placement
    // vptr  0x8

    HUTIO() : mPlacementObject(0), field_0x4(0) {} // inlined in PCTTarget's constructor
    virtual ~HUTIO() {}                            // 0x177CF0

    // Wii's name, a function there; inlined on PS2.
    int RotatePoint(CTilePt &in, CTilePt &out, int width, int height, u32 direction);
    int ReadHutRecipe(HutRecipe *recipe, u32 id); // 0x2EE150, Wii's name
    int PlaceHut(HutRecipe *recipe, const CTilePt &tile, int direction);                     // 0x2EE940
    int AddObject(const CTilePt &tile, int rotation, int guid);                              // 0x2EEBB8
    int MakeHutPlacementObject(HutRecipe *recipe);                                           // 0x2EED18
    int IsValidFinalHutLocation(HutRecipe *recipe, const CTilePt &tile, int direction);      // 0x2EEF08
    int IsHutPlacementObjectInBounds(HutRecipe *recipe, const CTilePt &tile, int direction); // 0x2EF458
    int PlaceHutPlacementObject(HutRecipe *recipe, const CTilePt &tile, int direction);      // 0x2EF6A0
    void DeleteHutPlacementObject();                                                         // 0x2F9D80
    void SetColor(const CTilePt &tile, cXMTObject *object, bool valid);                      // 0x2EF908, Wii's name
};

#endif
