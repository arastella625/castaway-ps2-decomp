#include "engine/effects/FrameEffectsManager.h"

// Wii: a template in the unnamed namespace. `to` at `end`, `from` at `start`, and close to either
// end exactly that. Its two copies divide, so they are not written here.
// The library's, called for real: under its own name GCC turns fabsf into abs.s.
f32 CallFabsf(f32 x) __asm__("fabsf"); // 0x35D6E8

template <class T> T InterpolateLinear(const T &from, const T &to, f32 start, f32 end, f32 time);
template <> f32 InterpolateLinear(const f32 &from, const f32 &to, f32 start, f32 end, f32 time); // 0x3EA018
template <> EVec3 InterpolateLinear(const EVec3 &from, const EVec3 &to, f32 start, f32 end, f32 time); // 0x3E8FA8

MotionBlur::~MotionBlur() {}
Bloom::Bloom() {}
Bloom::~Bloom() {}
DepthOfField::~DepthOfField() {}
// The three PS2 classes' destructors have the one above inline, so all six were inline in the
// game; only one of the two sets can be written as functions of this file.

// The PS2 draws none of them.
void MotionBlurPS2::Draw(ERC *erc) {}
void BloomPS2::Draw(ERC *erc) {}
void DepthOfFieldPS2::Draw(ERC *erc) {}

void FrameEffect::Enable(bool enable)
{
    if (!enable && mState == 1)
        return;
    int state = enable ? 2 : 8;
    mState = state;
    OnStateChange(state);
    field_0x8 = 0.0f;
}

void FrameEffect::Update(f32 dt, ERC *erc)
{
    field_0x8 += dt;
    if (IsEffectRamping())
        UpdateTargetParameters(field_0x8);
    if (IsEffectRunning())
        Draw(erc);
    UpdateEffectState();
}

bool FrameEffect::IsEffectRamping() const
{
    return mState == 2 || mState == 8;
}

bool FrameEffect::IsEffectRunning() const
{
    return mState != 1;
}

// Faded in: 2 becomes 4. Faded out: 8 becomes 1.
void FrameEffect::UpdateEffectState()
{
    if (mState == 2 && EffectIsFinishedFadingIn(field_0x8)) {
        mState = 4;
        OnStateChange(4);
    } else if (mState == 8 && EffectIsFinishedFadingOut(field_0x8)) {
        mState = 1;
        OnStateChange(1);
    }
}

// Each effect goes from where it was when the fade started to its settings, or to nothing.
void MotionBlur::UpdateTargetParameters(f32 time)
{
    if (mState == 2) {
        field_0x20.mColorOffset = InterpolateLinear(field_0x2c.mColorOffset, mTarget.mColorOffset, 0.0f, mFadeInTime, time);
        field_0x20.mPreviousFrameBlendAmount = InterpolateLinear(field_0x2c.mPreviousFrameBlendAmount, mTarget.mPreviousFrameBlendAmount, 0.0f, mFadeInTime, time);
        field_0x20.mDownSampleLevel = mTarget.mDownSampleLevel;
    } else if (mState == 8) {
        field_0x20.mColorOffset = InterpolateLinear(field_0x2c.mColorOffset, 0.0f, 0.0f, mFadeOutTime, time);
        field_0x20.mPreviousFrameBlendAmount = InterpolateLinear(field_0x2c.mPreviousFrameBlendAmount, 0.0f, 0.0f, mFadeOutTime, time);
        field_0x20.mDownSampleLevel = 0;
    }
}

void MotionBlur::OnStateChange(int state)
{
    if (state == 2 || state == 8)
        field_0x2c = field_0x20;
}

bool MotionBlur::EffectIsFinishedFadingIn(f32 time) const
{
    return time >= mFadeInTime;
}

bool MotionBlur::EffectIsFinishedFadingOut(f32 time) const
{
    return time >= mFadeOutTime;
}

void Bloom::UpdateTargetParameters(f32 time)
{
    if (mState == 2) {
        field_0x40.mFrameAmp = mTarget.mFrameAmp;
        field_0x40.mBloomThreshold = InterpolateLinear(field_0x6c.mBloomThreshold, mTarget.mBloomThreshold, 0.0f, mFadeInTime, time);
        field_0x40.mBloomAmp = mTarget.mBloomAmp;
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 2; j++)
                field_0x40.mFrameBlends[i][j] = mTarget.mFrameBlends[i][j];
        }
    } else if (mState == 8) {
        field_0x40.mBloomThreshold = InterpolateLinear(field_0x6c.mBloomThreshold, 1.0f, 0.0f, mFadeOutTime, time);
    }
}

void Bloom::OnStateChange(int state)
{
    if (state == 2 || state == 8)
        field_0x6c = field_0x40;
}

bool Bloom::EffectIsFinishedFadingIn(f32 time) const
{
    return time >= mFadeInTime;
}

bool Bloom::EffectIsFinishedFadingOut(f32 time) const
{
    return time >= mFadeOutTime;
}

void DepthOfField::UpdateTargetParameters(f32 time)
{
    if (mState == 2) {
        field_0x28.mDownSampleLevel = mTarget.mDownSampleLevel;
        field_0x28.mTint = InterpolateLinear(field_0x3c.mTint, mTarget.mTint, 0.0f, mFadeInTime, time);
        field_0x28.mBlurFactor = InterpolateLinear(field_0x3c.mBlurFactor, mTarget.mBlurFactor, 0.0f, mFadeInTime, time);
    } else if (mState == 8) {
        field_0x28.mTint = InterpolateLinear(field_0x3c.mTint, EVec3(1.0f, 1.0f, 1.0f), 0.0f, mFadeOutTime, time);
        field_0x28.mBlurFactor = InterpolateLinear(field_0x3c.mBlurFactor, 0.0f, 0.0f, mFadeOutTime, time);
    }
}

void DepthOfField::OnStateChange(int state)
{
    if (state == 2 || state == 8)
        field_0x3c = field_0x28;
}

bool DepthOfField::EffectIsFinishedFadingIn(f32 time) const
{
    return time >= mFadeInTime;
}

bool DepthOfField::EffectIsFinishedFadingOut(f32 time) const
{
    return time >= mFadeOutTime;
}

void FrameEffectsManager::Init()
{
    mMotionBlur = new MotionBlurPS2;
    mBloom = new BloomPS2;
    mDepthOfField = new DepthOfFieldPS2;
}

void FrameEffectsManager::Shutdown()
{
    delete mMotionBlur;
    mMotionBlur = 0;
    delete mBloom;
    mBloom = 0;
    delete mDepthOfField;
    mDepthOfField = 0;
}

MotionBlur *FrameEffectsManager::MotionBlurObject()
{
    return mMotionBlur;
}

Bloom *FrameEffectsManager::BloomObject()
{
    return mBloom;
}

FrameEffect *FrameEffectsManager::DepthOfFieldObject()
{
    return mDepthOfField;
}

// Along the line from one value to the other, held at the ends.
template <>
EVec3 InterpolateLinear(const EVec3 &from, const EVec3 &to, f32 start, f32 end, f32 time)
{
    f32 length = end - start;
    if (CallFabsf(length) < 0.001f)
        return to;
    if (time > end - 0.001f)
        return to;
    if (time < start + 0.001f)
        return from;
    return from + (to - from) * (time - start) * (1.0f / length);
}

template <>
f32 InterpolateLinear(const f32 &from, const f32 &to, f32 start, f32 end, f32 time)
{
    f32 length = end - start;
    if (CallFabsf(length) < 0.001f)
        return to;
    if (time > end - 0.001f)
        return to;
    if (time < start + 0.001f)
        return from;
    return from + (to - from) * (time - start) / length;
}
