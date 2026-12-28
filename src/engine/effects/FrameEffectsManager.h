#ifndef ENGINE_EFFECTS_FRAMEEFFECTSMANAGER_H
#define ENGINE_EFFECTS_FRAMEEFFECTSMANAGER_H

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

class FrameEffectsManager {
public:
    u32 pad_0x0[2];
    FrameEffect *mDepthOfField; // 0x08

    void Init(); // 0x3E86E0
    FrameEffect *DepthOfFieldObject(); // 0x3E9EA8
};

#endif
