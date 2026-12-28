#ifndef ENGINE_EFFECTS_FRAMEEFFECTSETTINGS_H
#define ENGINE_EFFECTS_FRAMEEFFECTSETTINGS_H

#include "common/EVec3.h"
#include "common/types.h"
#include "engine/effects/FrameEffectsManager.h"

// What the full-screen effects are set to. Wii has the classes, their constructors and
// SetTargetSettings by these names; the fields are named by the keys the animation events use.

// Wii: MotionBlurSettings.
class MotionBlurSettings {
public:
    f32 mColorOffset;              // 0x0
    f32 mPreviousFrameBlendAmount; // 0x4
    int mDownSampleLevel;          // 0x8

    MotionBlurSettings()
    {
        mColorOffset = 0.12f;
        mPreviousFrameBlendAmount = 0.7f;
        mDownSampleLevel = 0;
    }
};
STATIC_ASSERT(MotionBlurSettings_size, sizeof(MotionBlurSettings) == 0xc);

// Wii: BloomSettings.
class BloomSettings {
public:
    f32 mFrameAmp;          // 0x0
    f32 mBloomThreshold;    // 0x4
    f32 mBloomAmp;          // 0x8
    f32 mFrameBlends[4][2]; // 0xc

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
STATIC_ASSERT(BloomSettings_size, sizeof(BloomSettings) == 0x2c);

// Wii: DepthOfFieldSettings.
class DepthOfFieldSettings {
public:
    int mDownSampleLevel; // 0x0
    EVec3 mTint;          // 0x4
    f32 mBlurFactor;      // 0x10

    DepthOfFieldSettings() : mDownSampleLevel(0), mTint(0.7f, 0.7f, 0.7f), mBlurFactor(1.0f) {}
};
STATIC_ASSERT(DepthOfFieldSettings_size, sizeof(DepthOfFieldSettings) == 0x14);

// Wii: MotionBlur, Bloom and DepthOfField, each a FrameEffect with the settings it fades to.
template <class Settings> class FrameEffectWithSettings : public FrameEffect {
public:
    u32 field_0x10;   // 0x10
    Settings mTarget; // 0x14

    // Wii: FrameEffect::SetFadeInTime and SetFadeOutTime, in seconds; inlined on PS2.
    void SetFadeInTime(f32 seconds) { ((f32 *)pad_0x0)[0] = seconds; }
    void SetFadeOutTime(f32 seconds) { ((f32 *)pad_0x0)[1] = seconds; }
    void SetTargetSettings(const Settings &settings) { mTarget = settings; }
};
typedef FrameEffectWithSettings<MotionBlurSettings> MotionBlur;
typedef FrameEffectWithSettings<BloomSettings> Bloom;
typedef FrameEffectWithSettings<DepthOfFieldSettings> DepthOfField;

#endif
