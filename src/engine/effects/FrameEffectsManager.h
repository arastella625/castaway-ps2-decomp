#ifndef ENGINE_EFFECTS_FRAMEEFFECTSMANAGER_H
#define ENGINE_EFFECTS_FRAMEEFFECTSMANAGER_H

#include "common/types.h"
#include "common/EVec3.h"

// Wii: FrameEffectsManager, the full-screen effects (depth of field and others) the camera
// director owns. 0xC bytes: CameraDirector's constructor allocates that much. Only what is
// called so far; game/ui/targets/tsc5/CHouseSelectMap.cpp still has its own copy from before
// this header.
// Wii: FrameEffect, one full-screen effect.
class ERC;
class FrameEffect {
public:
    f32 field_0x0; // 0x00
    f32 field_0x4; // 0x04
    f32 field_0x8; // 0x08  -1 to start with; Enable clears it
    int mState;    // 0x0c  Wii: GetEffectState. 1 is off already. Name ours.
    // vptr           0x10

    FrameEffect()
    {
        field_0x0 = 0.0f;
        field_0x4 = 0.0f;
        field_0x8 = -1.0f;
        mState = 1;
    }
    // Wii's names, in the order of its MotionBlurNGC table.
    virtual ~FrameEffect();
    virtual void UpdateTargetParameters(f32 dt);
    virtual void Draw(class ERC *erc) = 0;
    // Enable calls it with the state it has set. Name ours; the Wii's is EffectStateChanged.
    virtual void OnStateChange(int state);
    virtual bool EffectIsFinishedFadingIn(f32 time) const;
    virtual bool EffectIsFinishedFadingOut(f32 time) const;
    int GetEffectState() const { return mState; }
    void Enable(bool enable); // 0x3E9798
};

// The three effects. The class and settings names are the Wii's (MotionBlurNGC there, ours for
// PS2); the fields' are ours. Each has its settings three times.
struct MotionBlurSettings {
    f32 field_0x0;
    f32 field_0x4;
    int field_0x8;

    MotionBlurSettings()
    {
        field_0x0 = 0.12f;
        field_0x4 = 0.7f;
        field_0x8 = 0;
    }
};

// PS2 vtable 0x4FFB28.
class MotionBlur : public FrameEffect {
public:
    MotionBlurSettings field_0x14;
    MotionBlurSettings field_0x20;
    MotionBlurSettings field_0x2c;

    virtual ~MotionBlur();                               // 0x3E9528
    virtual void UpdateTargetParameters(f32 dt);         // 0x3E9978
    virtual void OnStateChange(int state);               // 0x3E9A58
    virtual bool EffectIsFinishedFadingIn(f32 time) const;  // 0x3E9A90
    virtual bool EffectIsFinishedFadingOut(f32 time) const; // 0x3E9AB0
};

// PS2 vtable 0x4FFA68.
class MotionBlurPS2 : public MotionBlur {
public:
    virtual ~MotionBlurPS2();     // 0x3E9708
    virtual void Draw(ERC *erc);  // 0x3E9FD0
};

// PS2 vtable 0x4FFAE8.
class Bloom : public FrameEffect {
public:
    u32 pad_0x14[0x21]; // 0x14  three BloomSettings of 0x2C bytes

    Bloom();                                             // 0x3E9558
    virtual ~Bloom();                                    // 0x3E96A8
    virtual void UpdateTargetParameters(f32 dt);         // 0x3E9AD0
    virtual void OnStateChange(int state);               // 0x3E9BB0
    virtual bool EffectIsFinishedFadingIn(f32 time) const;  // 0x3E9C28
    virtual bool EffectIsFinishedFadingOut(f32 time) const; // 0x3E9C48
};

// PS2 vtable 0x4FFA28.
class BloomPS2 : public Bloom {
public:
    virtual ~BloomPS2();          // 0x3E9738
    virtual void Draw(ERC *erc);  // 0x3E9FD8
};

struct DepthOfFieldSettings {
    int field_0x0;
    EVec3 field_0x4;
    f32 field_0x10;

    DepthOfFieldSettings() : field_0x0(0), field_0x4(0.7f, 0.7f, 0.7f), field_0x10(1.0f) {}
};

// PS2 vtable 0x4FFAA8.
class DepthOfField : public FrameEffect {
public:
    DepthOfFieldSettings field_0x14;
    DepthOfFieldSettings field_0x28;
    DepthOfFieldSettings field_0x3c;

    virtual ~DepthOfField();                             // 0x3E96D8
    virtual void UpdateTargetParameters(f32 dt);         // 0x3E9C68
    virtual void OnStateChange(int state);               // 0x3E9D80
    virtual bool EffectIsFinishedFadingIn(f32 time) const;  // 0x3E9DC8
    virtual bool EffectIsFinishedFadingOut(f32 time) const; // 0x3E9DE8
};

// PS2 vtable 0x4FF9E8.
class DepthOfFieldPS2 : public DepthOfField {
public:
    virtual ~DepthOfFieldPS2();   // 0x3E9768
    virtual void Draw(ERC *erc);  // 0x3E9FE0
};

class FrameEffectsManager {
public:
    MotionBlur *mMotionBlur;    // 0x00
    Bloom *mBloom;              // 0x04
    FrameEffect *mDepthOfField; // 0x08

    void Init(); // 0x3E86E0
    FrameEffect *DepthOfFieldObject(); // 0x3E9EA8
};

#endif
