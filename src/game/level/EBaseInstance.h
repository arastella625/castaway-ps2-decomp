#ifndef GAME_LEVEL_EBASEINSTANCE_H
#define GAME_LEVEL_EBASEINSTANCE_H

#pragma interface

#include "common/types.h"

class E3DWindow;
class ELevelDrawData;
class InstanceData;
struct EBound3;
struct EBoundSphere;
struct EMat4;

// Wii: EBaseInstance, the base of what a level draws. The slot order is the Wii's, and
// EMidLotInstance's PS2 vtable (0x4B3318) has the same one. The four bodies are this class's
// own, kept in EIStaticModel's family. The pointer to the table comes after the fields, as
// always on PS2, so it sits at 0x14. PS2 vtable 0x4B3698.
class EBaseInstance {
public:
    f32 mFade;              // 0x00  Wii +4, GetInstAlpha: EMidLotInstance::Init sets 1.0. Name ours
    int field_0x4;          // 0x04  BranchInstance::VisibilityTest: 1 always passes
    int mFrontPlaneFade;    // 0x08  Wii +0xC, ShouldFrontPlaneFade
    int mInterestFade;      // 0x0c  Wii +0x10, ShouldInterestFade
    int field_0x10;         // 0x10  Wii +0x14, EInstance::ShouldInterestFade(bool) sets it. ERLevel::Draw
                            //       asks VisibilityTest only where it is set

    // Wii: a function; inlined on PS2 (EInstance's constructor, 0x17C920).
    EBaseInstance()
    {
        mFade = 0.0f;
        field_0x4 = 0;
        mFrontPlaneFade = 1;
        mInterestFade = 1;
        field_0x10 = 1;
    }

    // Wii: functions; inlined on PS2 (ERLevel::Draw).
    f32 GetInstAlpha() const { return mFade; }
    void SetInstAlpha(f32 alpha)
    {
        if (alpha < 0.0f)
            alpha = 0.0f;
        else if (alpha > 1.0f)
            alpha = 1.0f;
        mFade = alpha;
    }
    bool ShouldFrontPlaneFade() const { return mFrontPlaneFade; }
    bool ShouldInterestFade() const { return mInterestFade; }

    virtual void DrawShadow(ELevelDrawData &data) = 0;
    virtual void DrawWithShadow(ELevelDrawData &data, EMat4 &mat, f32 c); // 0x1913F0
    virtual int VisibilityTest(E3DWindow &window) = 0;
    virtual const EBound3 *GetBounds() const = 0;
    virtual void GetBoundSphere(EBoundSphere &sphere); // 0x1913F8
    virtual int GetInstanceFlags();                    // 0x191400
    virtual InstanceData *GetInstanceData();                  // 0x191408
};

#endif
