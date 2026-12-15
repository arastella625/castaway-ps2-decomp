#ifndef GAME_EHOUSE_H
#define GAME_EHOUSE_H

#include "common/types.h"

class EOrderTableData;

// Wii: EIWall, the walls' render instance. Only what EHouse calls.
class EIWall {
public:
    ~EIWall(); // 0x31D178
};

// Wii: ERLevel, the level's scene. Only what EHouse calls.
class ERLevel {
public:
    void ResetLightLocations(); // 0x196F58
};

// Wii: EHouse, the lot's drawable house; _globals.mHouse is the current one.
class EHouse {
public:
    u32 pad_0x0;
    class EIObjectMan *mObjects; // 0x04  Wii too
    class EIWall *mWalls;     // 0x08  Wii: DestroyWalls deletes it. Name ours
    u32 pad_0xc[4];
    class ERLevel *mLevel;    // 0x1c  Wii: GetRLevel
    u32 pad_0x20[7];
    int mLot;                 // 0x3c  Wii GetLotNum

    // Wii: a function; PS2 inlines it as a word load (MUStatesLoadHouse::Update).
    int GetLotNum() const { return mLot; }
    ERLevel *GetRLevel() { return mLevel; }
    // Wii's name; inlined on PS2 (EGlobal::BeginSaveGame).
    void DestroyWalls()
    {
        if (mWalls) {
            delete mWalls;
            mWalls = 0;
        }
        mLevel->ResetLightLocations();
    }
    const char *GetHouseName(); // 0x347680, Wii's name
    void ReCalcHouse();        // 0x317F78, Wii's name
    void InsertHouseObject(EOrderTableData *data); // 0x347AB0
};

#endif
