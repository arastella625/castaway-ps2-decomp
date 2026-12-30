#ifndef GAME_EIWALLPART_H
#define GAME_EIWALLPART_H

#include "common/types.h"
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
// EIStaticModel: ChangeWallpaper calls EIStaticModel::ChangeShader on itself. PS2 offsets
// are the Wii's plus 0x18 from 0x38C on. Only what decompiled code reaches is laid out.
class EIWallPart : public EIStaticModel {
public:
    u8 pad_0x190[0x1fc];      // EIStaticModel ends at 0x190 (EMat4 aligns it to 16)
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

    // Every wall part comes from a zeroed block of the main heap.
    void *operator new(unsigned int size); // 0x347DC0

    bool IsOpaque();                           // 0x347B90
    void GetPoints(EVec2 &start, EVec2 &end);  // 0x3480B8
    void GetNormal(EVec2 &normal);             // 0x348140
    void ChangeWallpaper(u32 shader);          // 0x348218
    void GetShadowModel();                     // 0x347F40
    // Wii: an out-of-line const getter; inlined on PS2 (ISimsObjectModel::GetAdjacentRoom).
    s16 GetAdjacentRoom() const { return mRooms[1]; }

    // Wii's name. EHouse's constructor gives it to the level to draw the walls' shadows outside.
    static void DrawOutsideShadows(const TNodeList<EInstance *> &instances, const EVec3 &pos,
                                   ELevelDrawData &data); // 0x31B020
};

#endif
