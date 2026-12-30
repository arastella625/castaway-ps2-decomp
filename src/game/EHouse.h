#ifndef GAME_EHOUSE_H
#define GAME_EHOUSE_H

#include "common/eastl.h"
#include "common/types.h"
#include "common/EVec2.h"
#include "common/EVec3.h"
#include "engine/graphics/EInstance.h"
#include "game/level/EILight.h"
#include "game/level/EResource.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Lot.h"
#include "game/level/EOrderTableData.h"
#include "game/level/ERLevel.h"

class ERC;
class ISimInstance;
class ELevelDrawData;
namespace Level {
struct LightingEntry;
struct LightingSequence;
}

// Wii: EHouse, the lot's drawable house; _globals.mHouse is the current one.
class EHouse {
public:
    int field_0x0;            // 0x00  Wii: a byte, the constructor's last argument
    class EIObjectMan *mObjects; // 0x04  Wii too
    ERoom *mWalls;            // 0x08  Wii: DestroyWalls deletes it. Name ours
    int field_0xc;            // 0x0c  Wii +0x0C, a byte
    int field_0x10;           // 0x10  Wii +0x0D, a byte; Cleanup sets it
    int field_0x14;           // 0x14  Wii +0x0E, a byte
    int field_0x18;           // 0x18  Wii +0x0F, a byte; Cleanup clears it
    ERLevel *mLevel;          // 0x1c  Wii: GetRLevel
    EResource *field_0x20;    // 0x20  Wii +0x14: the model of the level's resource ID
    int mWallMode;            // 0x24  Wii +0x18, an EWallUpDownStateType: 1 and 2 take turns
    EILight **mRoomLights;    // 0x28  by room number; entry 0 isn't used. Name ours
    int mNumRoomLights;       // 0x2c
    f32 mHour;                // 0x30  Wii +0x24: Update, the time of day with its fraction. Name ours
    EVec2 mPos;               // 0x34  Wii +0x28: the constructor swaps the two coordinates
    int mLot;                 // 0x3c  Wii GetLotNum
    u32 pad_0x40[3];
    EInstance mInstance;      // 0x4c  InsertHouseObject gives its address away. Name ours
    EOrderTableData mOrderEntry; // 0xcc  name ours
    u8 pad_0x108[0xc];        // 0x108  Wii: an EVec3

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
    // The same, inlined (the constructor).
    const char *GetHouseNameInline();
    void ReCalcHouse();        // 0x317F78, Wii's name
    void InsertHouseObject(EOrderTableData *data); // 0x347AB0
    // Wii's names.
    void SetNextWallMode();   // 0x3476F0
    void Draw(ERC *erc);      // 0x347780
    void BuildHouse();                // 0x3174E8  Wii's name
    void Init();                      // 0x3476C0  Wii's name
    void Update();                    // 0x317DE0  Wii's name (ChangeHouseLoadHouse::Update)
    void UpdateRoomAmbient(const Level::LightingEntry &entry) const; // 0x3477D8
    void Cleanup();           // 0x347898
    void DestroyWalls();      // 0x347940
    void CleanUpRoomLights(); // 0x3479F0
    void UpdateRoomLights();  // 0x318178  Wii's name
    void InitRoomLighting();  // 0x318310  Wii's name
    void Refresh() const;     // 0x347AE8
};

#endif
