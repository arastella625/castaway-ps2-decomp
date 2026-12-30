#ifndef ENGINE_EFFECTS_FRAMEEFFECTSMANAGER_H
#define ENGINE_EFFECTS_FRAMEEFFECTSMANAGER_H

#pragma interface

#include "common/EVec3.h"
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
    f32 mFadeInTime; // 0x00
    f32 mFadeOutTime; // 0x04
    f32 field_0x8; // 0x08  -1 to start with; Enable clears it
    int mState;    // 0x0c  Wii: GetEffectState. 1 is off already. Name ours.
    // vptr           0x10

    FrameEffect()
    {
        mFadeInTime = 0.0f;
        mFadeOutTime = 0.0f;
        field_0x8 = -1.0f;
        mState = 1;
    }
    // Wii's names, in the order of its MotionBlurNGC table.
    virtual ~FrameEffect() {} // 0x3E9FE8
    virtual void UpdateTargetParameters(f32 time) = 0;
    virtual void Draw(class ERC *erc) = 0;
    // Enable calls it with the state it has set. Name ours; the Wii's is EffectStateChanged.
    virtual void OnStateChange(int state) = 0;
    virtual bool EffectIsFinishedFadingIn(f32 time) const = 0;
    virtual bool EffectIsFinishedFadingOut(f32 time) const = 0;
    // Wii's names, in seconds; inlined on PS2.
    void SetFadeInTime(f32 seconds) { mFadeInTime = seconds; }
    void SetFadeOutTime(f32 seconds) { mFadeOutTime = seconds; }
    int GetEffectState() const { return mState; }
    void Enable(bool enable); // 0x3E9798
    void Update(f32 dt, ERC *erc);  // 0x3E97F8
    bool IsEffectRamping() const;   // 0x3E9880  fading in or out
    bool IsEffectRunning() const;   // 0x3E98A8
    void UpdateEffectState();       // 0x3E98B8
};

// The three effects. The class and settings names are the Wii's (MotionBlurNGC there, ours for
// PS2); the settings' fields are named by the keys the
// animation events use (FrameEffectEvents.cpp). Each has its settings three times.
struct MotionBlurSettings {
    f32 mColorOffset;
    f32 mPreviousFrameBlendAmount;
    int mDownSampleLevel;

    MotionBlurSettings()
    {
        mColorOffset = 0.12f;
        mPreviousFrameBlendAmount = 0.7f;
        mDownSampleLevel = 0;
    }
};

// PS2 vtable 0x4FFB28.
class MotionBlur : public FrameEffect {
public:
    MotionBlurSettings mTarget;
    MotionBlurSettings field_0x20;
    MotionBlurSettings field_0x2c;

    void SetTargetSettings(const MotionBlurSettings &settings) { mTarget = settings; }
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

struct BloomSettings {
    f32 mFrameAmp;
    f32 mBloomThreshold;
    f32 mBloomAmp;
    f32 mFrameBlends[4][2]; // 0x0c

    BloomSettings()
    {
        for (int i = 0; i < 4; i++) {
            mFrameBlends[i][0] = 0.5f;
            mFrameBlends[i][1] = 1.0f;
        }
        mFrameAmp = 1.0f;
        mBloomThreshold = 0.9f;
        mBloomAmp = 0.7f;
    }
};

// PS2 vtable 0x4FFAE8.
class Bloom : public FrameEffect {
public:
    BloomSettings mTarget;
    BloomSettings field_0x40;
    BloomSettings field_0x6c;

    Bloom();                                             // 0x3E9558
    void SetTargetSettings(const BloomSettings &settings) { mTarget = settings; }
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
    int mDownSampleLevel;
    EVec3 mTint;
    f32 mBlurFactor;

    DepthOfFieldSettings(f32 value = 1.0f) : mDownSampleLevel(0), mTint(0.7f, 0.7f, 0.7f), mBlurFactor(value) {}
};

// PS2 vtable 0x4FFAA8.
class DepthOfField : public FrameEffect {
public:
    DepthOfFieldSettings mTarget; // 0x14  Wii too
    DepthOfFieldSettings field_0x28;
    DepthOfFieldSettings field_0x3c;

    void SetTargetSettings(const DepthOfFieldSettings &settings) { mTarget = settings; }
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
    void Shutdown();                   // 0x3E9E08
    MotionBlur *MotionBlurObject();    // 0x3E9E98
    Bloom *BloomObject();              // 0x3E9EA0
    FrameEffect *DepthOfFieldObject(); // 0x3E9EA8
};

#endif
