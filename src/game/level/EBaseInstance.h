#ifndef GAME_LEVEL_EBASEINSTANCE_H
#define GAME_LEVEL_EBASEINSTANCE_H

#pragma interface

#include "common/types.h"

class E3DWindow;
class ELevelDrawData;
struct EBound3;
struct EBoundSphere;
struct EMat4;

// Wii: EBaseInstance, the base of what a level draws. The slot order is the Wii's, and
// EMidLotInstance's PS2 vtable (0x4B3318) has the same one. The four bodies are this class's
// own, kept in EIStaticModel's family. The pointer to the table comes after the fields, as
// always on PS2, so it sits at 0x14.
class EBaseInstance {
public:
    f32 mFade;       // 0x00  Wii +4: EMidLotInstance::Init sets 1.0. Name ours
    int field_0x4;   // 0x04  BranchInstance::VisibilityTest: 1 always passes
    u32 pad_0x8[3];  // 0x08

    virtual void DrawShadow(ELevelDrawData &data) = 0;
    virtual void DrawWithShadow(ELevelDrawData &data, EMat4 &mat, f32 c); // 0x1913F0
    virtual int VisibilityTest(E3DWindow &window) = 0;
    virtual const EBound3 *GetBounds() const = 0;
    virtual void GetBoundSphere(EBoundSphere &sphere); // 0x1913F8
    virtual int GetInstanceFlags();                    // 0x191400
    virtual void *GetInstanceData();                   // 0x191408
};

#endif
