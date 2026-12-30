#ifndef GAME_ISIMSOBJECTMODEL_H
#define GAME_ISIMSOBJECTMODEL_H

#include "common/types.h"
#include "game/animation/SAnimator2.h"

class EIWallPart;
class cXObject;

// Wii: ISimsObjectModel (game/unity), the model of a simulator object on the lot: an
// ISimInstance, so an EIStaticModel, like ESim, whose EAnimController sits at the same place.
// Its vtable is not laid out yet; only what the decompiled bodies read is declared. PS2
// offsets are the Wii's plus 0x24 from 0x390 to 0x4F0, then 0x2C.
class ISimsObjectModel {
public:
    u8 pad_0x0[0x390];
    cXObject *mObject;               // 0x390  Wii +0x36C: Create's object
    u8 pad_0x394[0x8];
    EAnimController mAnimController; // 0x39c  Wii +0x378
    u8 pad_0x418[0x164];
    EIWallPart *mWall;               // 0x57c  Wii +0x550: a portal's wall, found by
                                     //        SetWallForPortal. Name ours

    // Wii's names.
    s16 GetAdjacentRoom(bool refresh); // 0x34C740
    void UpdateAnimController();       // 0x34C8C8
    void SetWallForPortal();           // 0x332560
};

#endif
