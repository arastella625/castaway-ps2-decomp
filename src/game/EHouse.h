#ifndef GAME_EHOUSE_H
#define GAME_EHOUSE_H

#include "common/types.h"
#include "common/EVec2.h"
#include "common/EVec3.h"
#include "engine/graphics/EInstance.h"
#include "game/level/EResource.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Lot.h"

class ERC;
class ISimInstance;
struct EOrderTableData;
namespace Level {
struct LightingEntry;
}

// Wii: EILight, a light the level owns. EHouse::CleanUpRoomLights calls the destructor in
// EStorable's slot.
class EILight : public EStorable {
public:
    u8 pad_0x4[0x8c];
    f32 mIntensity; // 0x90
    EVec3 mColor;   // 0x94

    // Wii's names; inlined on PS2.
    void SetIntensity(f32 intensity) { mIntensity = intensity; }
    void SetColor(const EVec3 &color) { mColor = color; }
};

// Wii: ERLevel, the level's scene. Only what EHouse calls.
class ERLevel : public EResource {
public:
    void ResetLightLocations();            // 0x196F58
    void Draw(ERC *erc);                   // 0x1872E8
    void InitializeLightingGrid();         // 0x196F38
    void SetRoomCount(int count);          // 0x18A4E8
    void RemoveLight(EILight *light);      // 0x196380
    void InsertHouseObject(EOrderTableData *data); // 0x1970A0
    void RemoveInstance(ISimInstance *instance); // 0x186B70  Wii: takes an EInstance
    // Wii: a function; inlined on PS2 (EHouse::SetNextWallMode).
    void SetWallFadeState(int mode) { *(int *)((u8 *)this + 0x2f698) = mode; }
};

// Wii: EHouse, the lot's drawable house; _globals.mHouse is the current one.
class EHouse {
public:
    u32 pad_0x0;
    class EIObjectMan *mObjects; // 0x04  Wii too
    ERoom *mWalls;            // 0x08  Wii: DestroyWalls deletes it. Name ours
    u32 pad_0xc;
    int field_0x10;           // 0x10  Wii +0x0D, a byte; Cleanup sets it
    u32 pad_0x14;
    int field_0x18;           // 0x18  Wii +0x0F, a byte; Cleanup clears it
    ERLevel *mLevel;          // 0x1c  Wii: GetRLevel
    int field_0x20;           // 0x20  Wii +0x14
    int mWallMode;            // 0x24  Wii +0x18, an EWallUpDownStateType: 1 and 2 take turns
    EILight **mRoomLights;    // 0x28  by room number; entry 0 isn't used. Name ours
    int mNumRoomLights;       // 0x2c
    u32 pad_0x30[3];
    int mLot;                 // 0x3c  Wii GetLotNum
    u32 pad_0x40[3];
    EInstance mInstance;      // 0x4c  InsertHouseObject gives its address away. Name ours
    u8 pad_0xcc[0x48];        // 0xcc  Wii: an EOrderTableData, then an EVec3

    // Wii: EHouse(const EVec2 &, int, ERLevel *, bool, bool, bool, bool).
    EHouse(const EVec2 &a, int lot, ERLevel *level, bool b, bool c, bool d, bool e); // 0x317228
    // Wii: a function; inlined on PS2 (EGlobal::ClearCurHouse).
    ~EHouse()
    {
        LotManager::InstanceOutOfLine()->SetLotExitTimeNow();
        Cleanup();
    }

    // Wii: a function; PS2 inlines it as a word load (MUStatesLoadHouse::Update).
    int GetLotNum() const { return mLot; }
    ERLevel *GetRLevel() { return mLevel; }
    // Wii: DestroyWalls, also inlined on PS2 (EGlobal::BeginSaveGame).
    void DestroyWallsInline()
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
    // Wii's names.
    void SetNextWallMode();   // 0x3476F0
    void Draw(ERC *erc);      // 0x347780
    void UpdateRoomAmbient(const Level::LightingEntry &entry) const; // 0x3477D8
    void Cleanup();           // 0x347898
    void DestroyWalls();      // 0x347940
    void CleanUpRoomLights(); // 0x3479F0
    void Refresh() const;     // 0x347AE8
};

#endif
