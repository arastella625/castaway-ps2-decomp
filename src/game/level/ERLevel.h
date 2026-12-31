#ifndef GAME_LEVEL_ERLEVEL_H
#define GAME_LEVEL_ERLEVEL_H

#include "engine/graphics/ELights.h"
#include "engine/graphics/RaycastLastHit.h"
#include "common/EVec3.h"
#include "common/eastl.h"
#include "base/core/EHashTable.h"
#include "base/core/ENodeList.h"
#include "base/core/ERedBlackTree.h"
#include "game/level/EResource.h"

class EBaseInstance;
class EILight;
class EInstance;
class ELevelDrawData;
class ELightGrid;
class EMidLotInstance;
class ERC;
class cXObject;
struct EBound3;
struct EBoundSphere;
struct EOrderTableData;
template <class T> class TNodeList;
namespace Level {
struct LightingEntry;
struct LightingSequence;
}

class ERLevel;
class WallPostInstance;

// Wii: WallPostStorage, a grid of posts, one for each corner of the lot's tiles. Field names ours.
class WallPostStorage {
public:
    u8 mX;                           // 0x00  Wii +0x4, after a vptr
    u8 mY;                           // 0x01
    u8 mWidth;                       // 0x02
    u8 mHeight;                      // 0x03
    u16 mNumPosts;                   // 0x04
    WallPostInstance **mPosts;       // 0x08  with gaps

    // Wii: functions; PS2 inlines all three.
    void Allocate();
    WallPostInstance *Get(u8 x, u8 y) const
    {
        if (x >= mX && x < (u8)(mX + mWidth) && y >= mY && y < (u8)(mY + mHeight))
            return mPosts[(u8)(y - mY) * mWidth + (u8)(x - mX)];
        return 0;
    }
    void Set(u8 x, u8 y, WallPostInstance *post)
    {
        if (x >= mX && x < (u8)(mX + mWidth) && y >= mY && y < (u8)(mY + mHeight))
            mPosts[(u8)(y - mY) * mWidth + (u8)(x - mX)] = post;
    }
};

// Wii: WallPostCollection, the posts at the ends of the lot's walls, inside ERLevel's bytes from
// 0x2b14c on.
class WallPostCollection : public WallPostStorage {
public:
    // Wii's names for the two; the values' names are ours.
    enum PostHeight { kPostLow, kPostFull, kPostRoof };
    enum PostStyle { kPostStyle0, kPostStyle1, kPostStyle2, kPostStyle3 };

    u32 pad_0xc;
    ERLevel *mLevel;    // 0x10  Wii too
    u32 mModels[3][4];  // 0x14  by height and style. Name ours
    bool mInitialized;  // 0x44  a byte on Wii. Name ours

    void Initialize(); // Wii; inlined on PS2
    void SetPost(const EVec3 &position, PostHeight height, PostStyle style, cXObject *object); // 0x18D198
    static void FindWallBounds(cXObject *object, EBound3 &bounds); // 0x18D730
    void UpdateWallPosts(cXObject *object); // 0x18DA58
    void Update();                          // 0x1974C8
    static void FindRoofBounds(cXObject *object, EBound3 &bounds); // 0x18D5A0
};

STATIC_ASSERT(WallPostCollection, sizeof(WallPostCollection) == 0x48);

// Wii: ERLevel, the level's scene: every instance that is drawn, by room, by update order and by
// ID. The offsets come from the functions in ERLevel.cpp; except where a
// comment says otherwise the fields' names are ours.
class ERLevel : public EResource {
public:
    enum { MAX_INSTANCES = 2048, MAX_MID_LOT_INSTANCES = 2048 };

    f32 mGroundHeight;           // 0x00014  the shadows of the outer lots are drawn 0.3 above it
    u8 mLightGrid[0x2ac00];      // 0x00018  an ELightGrid: GetLightGrid
    ELights mSkyLights;          // 0x2ac18  GetSkyLights
    int field_0x2ad10;           // 0x2ad10  a byte on Wii: EHouse::UpdateRoomLights keeps it off while
                                 //          the lighting tuning allows the grid
    int field_0x2ad14;           // 0x2ad14  the first outer lot instance is the sum of these two
    int field_0x2ad18;           // 0x2ad18
    u8 pad_0x2ad1c[4];           // 0x2ad1c
    int mNumRoofs;               // 0x2ad20  ERoom::CalRoofOpaque: what may cover a room
    EInstance *mRoofs[50];       // 0x2ad24
    // Three more lists of instances that DeallocateSub deletes. What is in them is open.
    int mNumInstances2adec;      // 0x2adec
    EInstance *mInstances2adf0[100]; // 0x2adf0
    int mNumInstances2af80;      // 0x2af80
    EInstance *mInstances2af84[10]; // 0x2af84
    int mNumInstances2afac;      // 0x2afac
    EInstance *mInstances2afb0[100]; // 0x2afb0
    // One bit a tile, by y and x. cFixedWorld::Load copies them to the tile flags and deletes them.
    // Names ours.
    class BitArray2D *mBuildableTiles; // 0x2b140  flag 1
    class BitArray2D *mClearTiles;     // 0x2b144  flags 0x10 and 0x20 are off where it's set
    class BitArray2D *mFlag80Tiles;    // 0x2b148  flag 0x80
    WallPostCollection mWallPosts; // 0x2b14c
    bool mMidLotInitDone;        // 0x2b194  Wii's getter: MidLotInitDone
    EVec3 mShadowEye;            // 0x2b198  where the shadow's window looks from. Names ours
    f32 mShadowFarPlane;         // 0x2b1a4  DrawShadowMask: 1000000
    u8 pad_0x2b1a8[8];           // 0x2b1a8
    u8 mShadowMatrix[0x40];      // 0x2b1b0  an EMat4, DrawWithShadow's second argument
    u8 mShadowWindow[0x350];     // 0x2b1f0  an E3DWindow, its third
    ENodeList mLights;           // 0x2b540  a TNodeList<EILight *>
    EOrderTableData *mOrderTable; // 0x2b54c  this frame's entries
    int mNumOrderTableEntries;   // 0x2b550
    // The depths of last frame's entries, and what turns one into an order. Names ours.
    f32 mSortFar;                // 0x2b554  Draw keeps last frame's mSortMax here
    f32 mSortScale;              // 0x2b558  46 over the range
    f32 mSortMin;                // 0x2b55c  Init: 0
    f32 mSortMax;                // 0x2b560  Init: 100
    u8 pad_0x2b564[0xc];         // 0x2b564
    u8 mDrawData[0x80];          // 0x2b570  an ELevelDrawData, DrawWithShadow's first argument
    EVec3 mCameraPos;            // 0x2b5f0
    u8 pad_0x2b5fc[0xc];         // 0x2b5fc
    ERC *mRC;                    // 0x2b608  what Draw records into
    class E3DWindow *mWindow;    // 0x2b60c  the same data's: the window it looks through
    u8 pad_0x2b610[4];           // 0x2b610
    int field_0x2b614;           // 0x2b614  Draw clears it, a byte on Wii
    u8 pad_0x2b618[0x18];        // 0x2b618
    EHashTable mInstancesByID;   // 0x2b630  Wii: AddInstanceToIdMap
    ERedBlackTree mUpdateTree;   // 0x2b640  by GetUpdatePriority
    EInstance **mFloors;         // 0x2b64c  by room
    EOrderTableData **mFloorEntries; // 0x2b650  by room
    ENodeList mWalls;            // 0x2b654
    ENodeList mShadowCasters;    // 0x2b660  Wii: AddShadowCaster
    ENodeList mShadowReceivers;  // 0x2b66c  Wii: AddShadowReceiver, of EBaseInstance
    int mNumRooms;               // 0x2b678  the last entry of the two arrays is for "no room"
    EInstance *mInstances[MAX_INSTANCES]; // 0x2b67c
    int mNumInstances;           // 0x2d67c  Wii: GetNumInstances
    int mFirstWall;              // 0x2d680  the walls' place in mInstances, -1 for none
    int mLastWall;               // 0x2d684
    int mNumOuterLotInstances;   // 0x2d688  Wii: GetNumOuterLotInstances
    int mMostInstances;          // 0x2d68c
    EInstance *mDrawnInstances[MAX_INSTANCES]; // 0x2d690  what Draw found in sight. Names ours
    int mNumDrawnInstances;      // 0x2f690
    EOrderTableData *mHouseObjects; // 0x2f694
    int mWallFadeState;          // 0x2f698  Wii: WallFadeState
    void (*mDrawWallShadows)(const TNodeList<EInstance *> &instances, const EVec3 &pos,
                             ELevelDrawData &data); // 0x2f69c
    f32 mRainBlend;              // 0x2f6a0  Wii: SetRainBlend
    EOrderTableData *mDOFForeground; // 0x2f6a4  sorted by field_0x4
    u8 mSun[0xbc];               // 0x2f6a8  an EIDirLight: GetSun
    u8 mSunAmbient[0xb0];        // 0x2f764  an EILight: GetSunAmbient
    u8 mMoon[0xbc];              // 0x2f814  an EIDirLight: GetMoon
    const Level::LightingSequence *mDayNightLightTable; // 0x2f8d0
    f32 mSunrise;                // 0x2f8d4  Wii: SetSunTimes. Name ours
    f32 mSunset;                 // 0x2f8d8  read next to it at 0x18AFE8. Name ours
    f32 mSunYawOffset;           // 0x2f8dc
    u32 pad_0x2f8e0;             // 0x2f8e0
    f32 mPointLightDimmer;       // 0x2f8e4  Wii: GetPointLightDimmer
    EMidLotInstance *mMidLotInstances[MAX_MID_LOT_INSTANCES]; // 0x2f8e8
    int mNumMidLotInstances;     // 0x318e8
    int mNumDrawnMidLotInstances; // 0x318ec  Draw counts them. Name ours
    int mOwnsMidLotInstances;    // 0x318f0
    u32 mMidLotObjects[3];       // 0x318f4  Wii: an eastl::vector<MidLotObject>

    // The ten of EResource's that the class has too (Wii); declared so that no file that
    // includes this one writes a destructor or a vtable of its own.
    static const u32 kMidLotObjectResIDs[20]; // 0x4B1B08  Wii's name: the model of each type
    static bool m_drawingOrderTable; // 0x49211C  Wii's names
    static bool m_fillingOrderTable; // 0x492120

    ERLevel();
    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~ERLevel();
    virtual void Read(EStream &stream);
    virtual void Write(EStream &stream);
    virtual void Load(EFile &file);
    virtual void Init();                   // 0x186A60
    virtual void Refresh(EFile *file);     // 0x185EE8

    static ERLevel *AllocAndLoadLevel(EFile &file);   // 0x195F68
    void AddInstancesFromBoundTree(EStorable *node);  // 0x195EA0
    void DestroyInstancesOriginallyReadByLevel();     // 0x195FE8
    void Deallocate();                                // 0x196080
    void DeallocateSub();                             // 0x186108
    void DeallocateMidlotInstances();                 // 0x196148
    void InsertInstance(EInstance *instance, EInstance *parent); // 0x1961F8
    void InsertWall(EInstance *wall, bool listed);    // 0x196240
    void RemoveWall(EInstance *wall);                 // 0x1962B0
    void InsertSkydomeInstance(EInstance *instance);  // 0x1862C8  Wii's name
    void CreateMidLotObjects();                       // 0x18B860  Wii's name
    // Wii's names, inlined on PS2 (EHouse::BuildHouse and ReCalcHouse).
    void ClearWallIndexSaves() { mLastWall = mFirstWall = -1; }
    void UpdateRooms(int count)
    {
        if (count != mNumRooms)
            SetRoomCount(count);
    }
    void InsertLight(EILight *light);                 // 0x196308
    void RemoveLight(EILight *light);                 // 0x196380
    void AddInstanceToLevel(EInstance *instance);     // 0x1863E0
    void AddInstanceToLevelHead(EInstance *instance); // 0x1864E0
    void AddWallInstanceToLevel(EInstance *instance); // 0x186608
    void PrepareInstance(EInstance *instance);        // 0x1963F0
    void AddShadowCaster(EInstance *instance);        // 0x196440
    // Wii's name: the window that looks at the sphere from the light, and the matrix that puts a
    // point on its texture.
    void ShadowSetup(EVec3 eye, EBoundSphere sphere, ERC *erc); // 0x189278
    // Wii's name; inlined on PS2. Turns the shadow's window to the sphere and the drawing to its texture.
    void PreDrawShadows(const EBoundSphere &sphere);
    // Draws one instance into the shadow texture. False if the camera can't see it. Name ours.
    bool DrawShadowMask(EBaseInstance *instance, bool fromShadowCenter); // 0x189888
    void AddInstanceToRoom(EInstance *instance);      // 0x196470
    void RemoveInstanceFromRoom(EInstance *instance); // 0x186828
    int GetRoomIndex(EInstance *instance) const;      // 0x196548
    void NotifyInstanceMoved(EInstance *instance);    // 0x1965D0
    void AddInstanceToIdMap(EInstance *instance);     // 0x196690
    EMidLotInstance *FindMidLotInstance(int type);    // 0x1966E8  Wii: an eMidLotObjectType
    void GetAllMidLotInstances(int type, eastl::vector<EMidLotInstance *, eastl::allocator> &instances); // 0x186930
    void UnregisterFloorOTDs(EInstance *instance);    // 0x196740
    void RemoveInstance(EInstance *instance);         // 0x186B70
    void RemoveInstanceFromIdMap(EInstance *instance); // inlined on PS2, in ERLevel.cpp
    void SetBounds(EInstance *instance, const EBound3 &bounds); // 0x186D88
    EBound3 CalcBounds();                             // 0x186F18
    void Update();                                    // 0x1870E0
    void Draw(ERC *erc);                              // 0x1872E8
    void DrawOuterLotInstancesWithShadow(int first, bool all); // 0x1968A0
    void UpdateWallPosts(cXObject *object);           // 0x196A80
    void RegisterFloor(EOrderTableData &data);        // 0x189EE8
    void InsertInOrderTable(EOrderTableData &data);   // 0x196AA8
    void InsertInDOFForegroundObjectList(EOrderTableData &data); // 0x196C18
    void DrawOrderTableEntry(EOrderTableData *entry, ERC *rc);   // 0x18A098
    void DrawOrderTableSlot(EOrderTableData *entry);  // 0x196D80
    // Wii's names.
    void DrawOrderTable();                            // 0x18A280
    void UpdatePerRoomData();                         // 0x189DB0
    bool ObjectShouldBeOccluded(EInstance *instance); // 0x188BC0
    void DrawInstancesWithShadow(const ENodeList &receivers); // 0x196A78  empty on PS2
    // Wii: part of Draw. Name ours.
    void DrawShadows(const ENodeList &casters, int first, bool all); // 0x189680
    void SetRoomCount(int count);                     // 0x18A4E8
    void UpdateLightsIntensityScale(int room, EVec3 scale); // 0x196EA8
    void InitializeLightingGrid();                    // 0x196F38
    void ResetLightLocations();                       // 0x196F58
    void InterpolateLevelLighting(f32 time, Level::LightingEntry &entry);  // 0x18AF88
    void OutsideLightsInit(f32 time, Level::LightingEntry &entry);         // 0x196FF0
    void OutsideLightsUpdate(f32 time, Level::LightingEntry &entry, bool a); // 0x18B488  Wii's name
    void UpdateFloorLighting();                       // 0x197010
    void InsertHouseObject(EOrderTableData *data);    // 0x1970A0
    bool MidLotInitDone();                            // 0x1970C0
    // Wii's names, its spelling too: the nearest hit of a ray with the outer lots.
    bool FindOuterLotInteresection(EVec3 &from, EVec3 &dir, EVec3 &hit, f32 &distance,
                                   class RaycastLastHit *last);  // 0x18C1E8
    bool RaycastIntersectionStaticSubModel(class EIStaticSubModel *model, EVec3 &from, EVec3 &dir, EVec3 &hit,
                                           f32 &distance, bool a, class RaycastLastHit *last); // 0x18BC78
    // Rays a frame may cost: over the threshold, an ask gets its last answer again.
    static int m_raycastThisFrame; // 0x49210C  Wii's names
    static int m_raycastThreshold; // 0x492110
    static int m_raycastThrottled; // 0x492114
    static int m_raycastDelayed;   // 0x492118
    // The ground below a point outside the lot.
    static bool FindOuterLotIntersectionDown(const EVec3 &pos, f32 distance, f32 &height,
                                             class RaycastLastHit *last); // 0x18C4E8

    void GetLightsAtLocation(const EVec3 &pos, int room, ELights &lights); // 0x18BB20  Wii's name

    // Wii: functions; inlined on PS2.
    ELightGrid *GetLightGrid() { return (ELightGrid *)mLightGrid; }
    // Wii: a member of the level's ELightGrid. The second set is the one the sky is lit by.
    ELights *GetOuterLotLights() { return (ELights *)(mLightGrid + 0x2ab00); }
    EILight *GetSun() { return (EILight *)mSun; }
    EILight *GetMoon() { return (EILight *)mMoon; }
    EILight *GetSunAmbient() { return (EILight *)mSunAmbient; }
    f32 GetPointLightDimmer() const { return mPointLightDimmer; }
    ELights *GetSkyLights() { return &mSkyLights; }
    void IncrementNumInstances()
    {
        ++mNumInstances;
        if (mNumInstances > mMostInstances)
            mMostInstances = mNumInstances;
    }
    void RefreshRoomAssignment(EInstance *instance)
    {
        RemoveInstanceFromRoom(instance);
        AddInstanceToRoom(instance);
    }
    void SetWallFadeState(int mode) { mWallFadeState = mode; }
    typedef void (*WallShadowsFunc)(const TNodeList<EInstance *> &instances, const EVec3 &pos,
                                    ELevelDrawData &data);
    void SetDrawWallShadowsFunc(WallShadowsFunc func) { mDrawWallShadows = func; }
    // BUG: the sunset is never kept. Nothing is stored for it in either build, and the self-assignment
    // is what moves the sunrise to $f1 in WeatherManager::CalculateSunData, its only inlined use.
    void SetSunTimes(f32 sunrise, f32 sunset)
    {
        mSunrise = sunrise;
        mSunset = mSunset;
    }
    void SetDayNightLightTable(const Level::LightingSequence *table) { mDayNightLightTable = table; }
    void SetRainBlend(f32 blend) { mRainBlend = blend; }
    void SetSunYawOffset(f32 offset) { mSunYawOffset = offset; }
};

#endif
