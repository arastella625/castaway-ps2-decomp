#ifndef GAME_EIWALLPART_H
#define GAME_EIWALLPART_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/CTilePt.h"
#include "common/EVec2.h"
#include "common/EVec3.h"
#include "game/level/EIStaticModel.h"

class EInstance;
class ELevelDrawData;
class EResource;
class TrapezoidFade;
class TileWalls;
template <class T> class TNodeList;

// Wii's name: the shadow model for a wall model that needs one.
u32 RemapWallShadowId(u32 modelId); // 0x324AD8

// Wii's name: the wall models, a row for each kind of wall. The row's fields are ours: the models by
// how the wall ends, and the portal type of a door or window in it.
struct WallTableRow {
    u32 mModels[9];
    int mPortalType;
};
struct WallTable {
    WallTableRow mPlain;       // 0x000
    WallTableRow mDoors[4];    // 0x028  by the object definition's entry 0x51
    WallTableRow mWindows[10]; // 0x0c8
};
extern WallTable g_wallTable; // 0x49AB00

// Wii: EIWallPart, a piece of wall the level draws (game/unity on Wii). It is an
// EIStaticModel: ChangeWallpaper calls EIStaticModel::ChangeShader on itself. PS2 vtables
// 0x4DBC38 and 0x4DBBF0. PS2 offsets
// are the Wii's plus 0x18 from 0x38C on. Only what decompiled code reaches is laid out.
class EIWallPart : public EIStaticModel {
public:
    int mSegment;            // 0x380  GetPoint
    int mSide;               // 0x384  for a diagonal
    CTilePt mTile;           // 0x388  the destructor destroys it. Name ours
    int mWallType[1];        // 0x38c  Wii +0x374, indexed by EInstance::GetContext (0 on
                             //        both). IsOpaque: 0x15 and 0x1F are see-through
    int field_0x390;         // 0x390  0xff, like mWallType, from the constructors
    // OptimizeOrderTable: the model's shaders in the order the walls draw them, and which one of the
    // sub-model's each is. Names ours.
    class ESubModelShader *mOrderedShaders[5]; // 0x394
    u8 mOrderedIndices[5];   // 0x3a8
    int field_0x3b0;         // 0x3b0  the constructors clear it
    static int GetWallType(u8 caps); // Wii; PS2 inlines it
    u32 mWallModelID;        // 0x3b4  Wii +0x39C: GetWallModelId's result. Name ours
    s16 mRooms[2];           // 0x3b8  Wii +0x3A0: the rooms on the wall's two sides, 0 for
                             //        outside. GetAdjacentRoom returns the second. Name ours
    EVec2 mLocalNormal;      // 0x3bc  Wii +0x3A4: SetOrient turns these four. Names ours
    EVec2 mLocalPoint;       // 0x3c4  Wii +0x3AC
    EVec2 mLocalStart;       // 0x3cc  Wii +0x3B4
    EVec2 mLocalEnd;         // 0x3d4  Wii +0x3BC
    EVec2 mNormal;           // 0x3dc  Wii +0x3C4: GetNormal
    f32 mDistance;           // 0x3e4  Wii +0x3CC: VisibilityTest's plane offset. Name ours
    EVec3 mStart;            // 0x3e8  Wii +0x3D0: GetPoints. Name ours
    EVec3 mEnd;              // 0x3f4  Wii +0x3DC: GetPoints. Name ours
    EResource *mWallpaper;   // 0x400  ChangeWallpaper's shader reference. Name ours
    f32 mAlpha[1];           // 0x404  Wii +0x3EC, by GetContext like mWallType
    u32 pad_0x408;
    EResource *mShadowModel; // 0x40c  GetShadowModel. Name ours
    int mNoFade;             // 0x410  Wii +0x3F8, a byte: always opaque. Name ours
    int mHasWindow;          // 0x414  Wii +0x3F9, a byte: GetWallModelId. Name ours
    u8 pad_0x418[8];

    static ETypeInfo m_typeInfo; // 0x5B8FF8

    // Every wall part comes from a zeroed block of the main heap.
#ifdef EIWALLPART_OUT_OF_LINE
    void *operator new(unsigned int size); // 0x347DC0
#else
    void *operator new(unsigned int size)
    {
        void *block = MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0);
        memset(block, 0, size);
        return block;
    }
#endif
    void operator delete(void *block) { MainHeap()->Free(block); }

    EIWallPart(); // 0x31A828
    EIWallPart(TileWalls &walls, int segment, int side, const CTilePt &tile); // 0x31A9C8

    virtual void SafeDelete();                       // 0x343040
    virtual const ETypeInfo *GetTypeInfo() const;    // 0x343078
    virtual const char *GetTypeName() const;         // 0x343088
    virtual u32 GetTypeKey() const;                  // 0x343098
    virtual u16 GetTypeVersion() const;              // 0x3430A8
    virtual ~EIWallPart();                           // 0x348158
    virtual int VisibilityTest(E3DWindow &window);   // 0x347FF8
    virtual void Draw(ELevelDrawData &data);         // 0x3480B0
    virtual void DrawShadow(ELevelDrawData &data);   // 0x31AEE0
    virtual void SetOrient(const EMat4 &orient);     // 0x31AD98
    virtual void RealizeShaderTuning();              // 0x3430E8
    virtual bool IsOpaque();                         // 0x347B90

    // Wii's names. The mode is an EWallUpDownStateType: up, cut away or down.
    void SetWallState(int mode, bool force);           // 0x31BB58
    void GetPoint(CTilePt &tile, bool acrossDiagonal); // 0x31B3A0
    // Returns whether any part faded.
    static bool DoFadeCollisonWallList(TrapezoidFade &fade, EVec3 &pos,
                                       TNodeList<EIWallPart *> &parts); // 0x31DDB8
    void SetVisible(bool visible);             // 0x3482F0  Wii's name: bit 0 of the flags
    void GetPoints(CTilePt &first, CTilePt &second, bool acrossDiagonal); // 0x31B508
    void GetPoints(EVec2 &start, EVec2 &end);  // 0x3480B8
    void GetNormal(EVec2 &normal);             // 0x348140
    // Wii: an out-of-line const getter; inlined on PS2 (DrawBPWallCaps).
    bool IsDiagonal() const { return (mSegment & 0x30) != 0; }
    // Wii: isDiagonal, static.
    static int isDiagonal(int segment) { return segment & 0x30; }
    // Wii's name.
    void SetForceFadeOff(bool on) { mNoFade = on; }
    void ChangeWallpaper(u32 shader);          // 0x348218
    EResource *GetWallpaperShader();           // 0x3482A8  Wii's name
    void GetShadowModel();                     // 0x347F40
    inline void GetShadowModelInline();        // EIWallPartInline.h; the constructor inlines it
    void OptimizeOrderTable();                 // 0x31A900  Wii's name
    // Wii: an out-of-line const getter; inlined on PS2 (ISimsObjectModel::GetAdjacentRoom).
    s16 GetAdjacentRoom() const { return mRooms[1]; }

    // Wii's name: the model for a segment of the walls, its rotation, and whether there is one.
    u32 GetWallModelId(const CTilePt &tile, TileWalls &walls, int segment, int side, f32 &rotation); // 0x31B718
    // Wii's name. EHouse's constructor gives it to the level to draw the walls' shadows outside.
    int GetVisible(int context) const; // 0x348318
    static void DrawOutsideShadows(const TNodeList<EInstance *> &instances, const EVec3 &pos,
                                   ELevelDrawData &data); // 0x31B020
};

#endif
