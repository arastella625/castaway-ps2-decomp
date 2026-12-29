#ifndef ENGINE_EFFECTS_FRAMEEFFECTSMANAGER_H
#define ENGINE_EFFECTS_FRAMEEFFECTSMANAGER_H

#include "common/EVec3.h"
#include "common/types.h"

// Wii: FrameEffectsManager, the full-screen effects (depth of field and others) the camera
// director owns. 0xC bytes: CameraDirector's constructor allocates that much. Only what is
// called so far; game/ui/targets/tsc5/CHouseSelectMap.cpp still has its own copy from before
// this header.
// Wii: FrameEffect, one full-screen effect.
class FrameEffect {
public:
    u32 pad_0x0[2];
    f32 field_0x8; // 0x08
    int mState;    // 0x0c  Wii: GetEffectState. 1 is off already. Name ours.
    // vptr           0x10

    virtual ~FrameEffect();
    virtual void field_vt2();
    virtual void field_vt3();
    // Enable calls it with the state it has set. Name ours.
    virtual void OnStateChange(int state);
    int GetEffectState() const { return mState; }
    void Enable(bool enable); // 0x3E9798
};

// Wii: DepthOfFieldSettings and DepthOfField, the effect that blurs the distance. Field names ours.
struct DepthOfFieldSettings {
    int field_0x0;  // 0x00
    EVec3 mColor;   // 0x04
    f32 field_0x10; // 0x10

    DepthOfFieldSettings() : field_0x0(0), mColor(0.7f, 0.7f, 0.7f), field_0x10(0.3f) {}
};
class DepthOfField : public FrameEffect {
public:
    DepthOfFieldSettings mTarget; // 0x14  Wii too

    void SetTargetSettings(const DepthOfFieldSettings &settings) { mTarget = settings; }
};

class FrameEffectsManager {
public:
    u32 pad_0x0[2];
    FrameEffect *mDepthOfField; // 0x08

    void Init(); // 0x3E86E0
    FrameEffect *DepthOfFieldObject(); // 0x3E9EA8
};

#endif
