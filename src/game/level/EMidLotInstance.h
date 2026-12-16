#ifndef GAME_LEVEL_EMIDLOTINSTANCE_H
#define GAME_LEVEL_EMIDLOTINSTANCE_H

#include "common/types.h"
#include "common/EBound3.h"
#include "common/EBoundSphere.h"

class ERLevel;

// Wii: MidLotObject, the placed object a mid-lot instance draws. Only what TreeInstance reads.
struct MidLotObject {
    u8 pad_0x0[0x18];
    f32 mWidth;  // 0x18  name ours: TreeInstance::GetArea multiplies it by the next
    f32 mDepth;  // 0x1c  name ours
    f32 mLength; // 0x20  TreeInstance::GetLength
};

// Wii: EMidLotInstance, the instance that draws a mid-distance lot. Only what decompiled code
// calls is declared, as plain member functions: the getters below are vtable slots on Wii
// (slots 3 to 6 of its vtable), but the base class and the PS2 vtable are not laid out yet.
// PS2 offsets are the Wii's to 0x1C and 4 more from the bounds on.
class EMidLotInstance {
public:
    u8 pad_0x0[0x18];
    int mInstanceFlags;          // 0x18   Wii too: GetInstanceFlags
    EBoundSphere mBoundSphere;   // 0x1c   Wii too: GetInstanceData points here
    u8 pad_0x2c[0x344];
    MidLotObject *mObject;       // 0x370  Wii +0x36C, the constructor's first argument
    int mObjectType;             // 0x374  Wii +0x370, eMidLotObjectType
    u8 pad_0x378[0xc];
    int mHidden;                 // 0x384  Wii: SetVisible, inlined on PS2
    EBound3 mBounds;             // 0x388  Wii +0x384: GetBounds
    ERLevel *mLevel;             // 0x3a0  Wii +0x39C: SetLevel
    u8 pad_0x3a4[0x10];
    int mAnimationFrozen;        // 0x3b4  Wii +0x3B0, a byte: FreezeAnimation. Name ours

    // Wii: a function, inlined on PS2 (CasSceneDefault::GetSimOrient). The controller is at
    // 0x2c0, still part of the padding above.
    class EAnimController *GetAnimController() { return (EAnimController *)((char *)this + 0x2c0); }
    const EBound3 *GetBounds() const;
    void GetBoundSphere(EBoundSphere &sphere);
    int GetInstanceFlags();
    void *GetInstanceData();
    void FreezeAnimation(); // 0x195CA0  CasSceneDefault::PlayClosingSequence calls it
};

// Wii: BranchInstance, a mid-lot instance of type 0 made from a MidLotObject. Its SetLevel is
// its own function on both builds (TreeBranchManager::SetLevel calls it); EMidLotInstance's is
// inline on Wii and stores the same field.
class BranchInstance : public EMidLotInstance {
public:
    void SetLevel(ERLevel *level);
};

// Wii: TreeInstance; the constructor stores the WindTree type at Wii +0x3B4.
class TreeInstance : public EMidLotInstance {
public:
    f32 GetLength() const;
    f32 GetArea() const;
};

#endif
