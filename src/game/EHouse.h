#ifndef GAME_EHOUSE_H
#define GAME_EHOUSE_H

#include "common/types.h"
#include "common/EVec2.h"
#include "common/EVec3.h"
#include "engine/graphics/EInstance.h"
#include "game/level/EILight.h"
#include "game/level/EResource.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Lot.h"
#include "game/level/EOrderTableData.h"

class ERC;
class ISimInstance;
class ELevelDrawData;
class ENodeList;
template <class T> class TNodeList;
namespace Level {
struct LightingEntry;
struct LightingSequence;
}

// Wii: ERLevel, the level's scene. Only what EHouse calls.
class ELights;
class ERLevel : public EResource {
public:
    void ResetLightLocations();            // 0x196F58
    // Wii's name: the ground below a point outside the lot.
    static bool FindOuterLotIntersectionDown(const EVec3 &pos, f32 distance, f32 &height,
                                             class RaycastLastHit *last); // 0x18C4E8
    void Draw(ERC *erc);                   // 0x1872E8
    void InitializeLightingGrid();         // 0x196F38
    void SetRoomCount(int count);          // 0x18A4E8
    void RemoveLight(EILight *light);      // 0x196380
    void InsertHouseObject(EOrderTableData *data); // 0x1970A0
    void RemoveInstance(EInstance *instance); // 0x186B70
    void RemoveInstanceFromRoom(EInstance *instance); // 0x186828  Wii's name
    void AddInstanceToRoom(EInstance *instance);      // 0x196470  Wii's name
    void InsertInstance(EInstance *instance, EInstance *parent); // 0x1961F8  Wii's name
    void RemoveWall(EInstance *wall);                 // 0x1962B0  Wii's name
    void RegisterFloor(EOrderTableData &data);        // 0x189EE8  Wii's name
    void InsertInOrderTable(EOrderTableData &data);   // 0x196AA8  Wii's name
    // Wii: a member of the level's ELightGrid (+0x18). The second set is the one the sky is lit by.
    ELights *GetOuterLotLights() { return (ELights *)((u8 *)this + 0x2ab18); }
    ELights *GetSkyLights() { return (ELights *)((u8 *)this + 0x2ac18); }
    void RefreshRoomAssignment(EInstance *instance)   // Wii: a function; inlined on PS2
    {
        RemoveInstanceFromRoom(instance);
        AddInstanceToRoom(instance);
    }
    void SetBounds(EInstance *instance, const EBound3 &bounds); // 0x186D88  Wii's name
    void UpdateWallPosts(class cXObject *object); // 0x196A80  Wii's name (ObjectModule::KillObject)
    // Wii: a function; inlined on PS2 (EHouse::SetNextWallMode).
    void SetWallFadeState(int mode) { *(int *)((u8 *)this + 0x2f698) = mode; }

    // Wii's names, all inlined on PS2 as stores (EHouse's constructor). The level is too large
    // to declare up to these offsets yet.
    typedef void (*WallShadowsFunc)(const TNodeList<class EInstance *> &instances, const EVec3 &pos,
                                    ELevelDrawData &data);
    void SetDrawWallShadowsFunc(WallShadowsFunc func) { *(WallShadowsFunc *)((u8 *)this + 0x2f69c) = func; }
    void SetDayNightLightTable(const Level::LightingSequence *table)
    {
        *(const Level::LightingSequence **)((u8 *)this + 0x2f8d0) = table;
    }
    void SetSunYawOffset(f32 offset) { *(f32 *)((u8 *)this + 0x2f8dc) = offset; }
};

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
    u32 pad_0x30;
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
    void Refresh() const;     // 0x347AE8
};

#endif
