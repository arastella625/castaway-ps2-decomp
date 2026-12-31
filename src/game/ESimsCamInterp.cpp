#include "game/interactor/CameraManager.h"
#include "common/EGlobal.h"
#include "common/EVec2.h"
#include "engine/effects/FrameEffectsManager.h"
#include "game/CameraDirector.h"
#include "game/ESimsCamMath.h"

bool InterpolateSmooth(EVec3 *value, const EVec3 &to, f32 speed, f32 seconds) __asm__("InterpolateSmooth__H1Z5EVec3_PX01RCX01ff_b");

// Wii: InterpolateLinear<f>, in an unnamed namespace there; the frame effects have a copy of their own.
f32 InterpolateLinearCam(const f32 &from, const f32 &to, f32 start, f32 end, f32 time);

// Wii: three functions, inlined on PS2. How fast each number moves, by the zoom.
inline f32 ESimsCam::CalcTranslationStiffness() const
{
    return InterpolateLinearCam(mParams->field_0x8, mParams->field_0xc, mParams->GetMinZoom(), mParams->GetMaxZoom(), mZoom);
}

inline f32 ESimsCam::CalcZoomStiffness() const
{
    return InterpolateLinearCam(mParams->field_0x18, mParams->field_0x1c, mParams->GetMinZoom(), mParams->GetMaxZoom(), mZoom);
}

inline f32 ESimsCam::CalcRotationStiffness() const
{
    return InterpolateLinearCam(mParams->field_0x10, mParams->field_0x14, mParams->GetMinZoom(), mParams->GetMaxZoom(), mZoom);
}

// Wii: __opR5EVec2__5EVec3CFv, as in EAnimController.cpp.
static inline const EVec2 &Flat(const EVec3 &v)
{
    return *(const EVec2 *)&v;
}

// Wii: WrapAngle, in an unnamed namespace there.
static inline void WrapAngle(f32 &angle)
{
    if (angle > 360.0f)
        angle -= 360.0f;
    else if (angle < 0.0f)
        angle += 360.0f;
}

// Wii: TurnOffMotionBlur, as above.
static inline void TurnOffMotionBlur(FrameEffectsManager *effects)
{
    if (effects) {
        MotionBlur *blur = effects->MotionBlurObject();
        if (blur) {
            blur->mFadeOutTime = 0.3f;
            blur->Enable(false);
        }
    }
}

// Moves the numbers in use towards the ones aimed at, the short way round for the two angles.
void ESimsCam::InterpolateActualCameraParamsToTarget(f32 seconds)
{
    if (!field_0x73c) {
        SnapActualCameraParamsToTargetOutOfLine();
        field_0x73c = 1;
        field_0x6a8 = 0.0f;
        return;
    }
    EVec2 before(Flat(mActual.mTarget));
    InterpolateSmooth(&mActual.mTarget, mTarget, CalcTranslationStiffness(), seconds);
    InterpolateSmooth(&mActual.mZoom, mZoom, CalcZoomStiffness(), seconds);
    if (mActual.mRotAng - mRotAng > 180.0f)
        mActual.mRotAng -= 360.0f;
    else if (mRotAng - mActual.mRotAng > 180.0f)
        mActual.mRotAng += 360.0f;
    InterpolateSmooth(&mActual.mRotAng, mRotAng, CalcRotationStiffness(), seconds);
    WrapAngle(mActual.mRotAng);
    if (mActual.mTilt - mTilt > 180.0f)
        mActual.mTilt -= 360.0f;
    else if (mTilt - mActual.mTilt > 180.0f)
        mActual.mTilt += 360.0f;
    InterpolateSmooth(&mActual.mTilt, mTilt, CalcRotationStiffness(), seconds);
    WrapAngle(mActual.mTilt);
    if (field_0x754 || field_0x758) {
        if (CallFabsf(mActual.mZoom - mZoom) < 0.0001f) {
            field_0x754 = 0;
            field_0x758 = 0;
            TurnOffMotionBlur(_globals.mCameraDirector->GetFrameEffectsManager());
        }
    } else {
        EVec3 left = mActual.mTarget - mTarget;
        if (CallFabsf(left.MagSq()) < 0.01f)
            mInterpolatingInLivemode = 0;
        else
            mInterpolatingInLivemode = 1;
    }
    EVec2 now(mActual.mTarget.x, mActual.mTarget.y);
    EVec2 moved = now - before;
    field_0x6a8 = fastsqrtf(moved.x * moved.x + moved.y * moved.y) / seconds;
}

void ESimsCam::SnapActualCameraParamsToTargetOutOfLine()
{
    SnapActualCameraParamsToTarget();
}

f32 InterpolateLinearCam(const f32 &from, const f32 &to, f32 start, f32 end, f32 time)
{
    if (time > end)
        return to;
    if (time < start)
        return from;
    return from + (to - from) * (time - start) / (end - start);
}
