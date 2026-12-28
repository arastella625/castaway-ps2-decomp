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
template <class T> class TNodeList;

// Wii's name: the shadow model for a wall model that needs one.
u32 RemapWallShadowId(u32 modelId); // 0x324AD8

// Wii: EIWallPart, a piece of wall the level draws (game/unity on Wii). It is an
// EIStaticModel: ChangeWallpaper calls EIStaticModel::ChangeShader on itself. PS2 vtables
// 0x4DBC38 and 0x4DBBF0. PS2 offsets
// are the Wii's plus 0x18 from 0x38C on. Only what decompiled code reaches is laid out.
class EIWallPart : public EIStaticModel {
public:
    int mSegment;            // 0x380  a TileWallsSegment: 0x30 are the diagonals. Name ours
    u8 pad_0x384[4];
    CTilePt mTile;           // 0x388  the destructor destroys it. Name ours
    int mWallType[1];        // 0x38c  Wii +0x374, indexed by EInstance::GetContext (0 on
                             //        both). IsOpaque: 0x15 and 0x1F are see-through
    u8 pad_0x390[0x28];
    s16 mRooms[2];           // 0x3b8  Wii +0x3A0: the rooms on the wall's two sides, 0 for
                             //        outside. GetAdjacentRoom returns the second. Name ours
    u8 pad_0x3bc[0x20];
    EVec2 mNormal;           // 0x3dc  Wii +0x3C4: GetNormal
    f32 mDistance;           // 0x3e4  Wii +0x3CC: VisibilityTest's plane offset. Name ours
    EVec3 mStart;            // 0x3e8  Wii +0x3D0: GetPoints. Name ours
    EVec3 mEnd;              // 0x3f4  Wii +0x3DC: GetPoints. Name ours
    EResource *mWallpaper;   // 0x400  ChangeWallpaper's shader reference. Name ours
    u8 pad_0x404[0x8];
    EResource *mShadowModel; // 0x40c  GetShadowModel. Name ours
    int mForceFadeOff;       // 0x410  the wall tool's previews set it

    static ETypeInfo m_typeInfo; // 0x5B8FF8

    // Every wall part comes from a zeroed block of the main heap.
    void *operator new(unsigned int size); // 0x347DC0
    void operator delete(void *block) { MainHeap()->Free(block); }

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

    void SetVisible(bool visible);             // 0x3482F0  Wii's name: bit 0 of the flags
    void GetPoints(EVec2 &start, EVec2 &end);  // 0x3480B8
    void GetNormal(EVec2 &normal);             // 0x348140
    void GetPoints(CTilePt &start, CTilePt &end, bool a); // 0x31B508  Wii's name
    // Wii: an out-of-line const getter; inlined on PS2 (DrawBPWallCaps).
    bool IsDiagonal() const { return (mSegment & 0x30) != 0; }
    // Wii: isDiagonal, static.
    static int isDiagonal(int segment) { return segment & 0x30; }
    // Wii's name.
    void SetForceFadeOff(bool on) { mForceFadeOff = on; }
    void ChangeWallpaper(u32 shader);          // 0x348218
    void GetShadowModel();                     // 0x347F40
    // Wii: an out-of-line const getter; inlined on PS2 (ISimsObjectModel::GetAdjacentRoom).
    s16 GetAdjacentRoom() const { return mRooms[1]; }

    // Wii's name. EHouse's constructor gives it to the level to draw the walls' shadows outside.
    static void DrawOutsideShadows(const TNodeList<EInstance *> &instances, const EVec3 &pos,
                                   ELevelDrawData &data); // 0x31B020
};

#endif
