#include "game/interactor/CameraManager.h"
#include "common/EGlobal.h"
#include "game/animation/SAnimator2.h"
#include "game/animation/TweakTools.h"
#include "game/interactor/InteractorManager.h"
#include "game/simulator/core2/cXPerson.h"

extern f32 _dt; // 0x49FDC4

// Wii: InterpolateSmooth, in an unnamed namespace there. Moves a value towards another one and
// says whether it has arrived.
template <class T>
inline bool InterpolateSmooth(T *value, const T &to, f32 speed, f32 seconds)
{
    f32 distance = to - *value;
    if (CallFabsf(distance) > 0.01f) {
        f32 step = distance * speed * seconds;
        if (CallFabsf(step) > CallFabsf(distance))
            step = distance;
        *value += step;
        return false;
    }
    *value = to;
    return true;
}

// The frame's time, from 0 to a quarter of a second.
inline f32 GetCameraSeconds()
{
    f32 seconds = _dt;
    return seconds >= 0.0f ? seconds <? 0.25f : 0.0f;
}

// Even states are settled; the odd one after each is the way there.
int ESimsCam::GetStateFromFlag(u16 flags, bool a)
{
    if (!a && !field_0x760)
        return mTrackState == 8 ? 8 : 9;
    int kind = flags & 0xf;
    flags &= 0xe000;
    if (flags) {
        switch (flags) {
        case 0x2000:
            return mTrackState == 10 ? 10 : 11;
        case 0x4000:
            return mTrackState == 12 ? 12 : 13;
        case 0x6000:
            return mTrackState == 14 ? 14 : 15;
        }
    } else {
        if (kind == 10)
            return mTrackState == 2 ? 2 : 3;
        if (kind == 11)
            return mTrackState == 6 ? 6 : 7;
        if (kind == 12)
            return mTrackState == 4 ? 4 : 5;
    }
    return mTrackState != 0;
}

void ESimsCam::TransitionToCameraParams(eCameraParamIdx from, eCameraParamIdx to)
{
    f32 seconds = GetCameraSeconds();
    bool minTilt = InterpolateSmooth(&mParams->mMinTilt, GetDefaultCameraParam(from)->mTilt,
                                     TerrainCameraTweakTool::kMinimumInterpStiffness, seconds);
    bool maxTilt = InterpolateSmooth(&mParams->mMaxTilt, GetDefaultCameraParam(to)->mTilt,
                                     TerrainCameraTweakTool::kMinimumInterpStiffness, seconds);
    bool minZoom = InterpolateSmooth(&mParams->mMinZoom, GetDefaultCameraParam(from)->mZoom,
                                     TerrainCameraTweakTool::kMinimumInterpStiffness, seconds);
    bool maxZoom = InterpolateSmooth(&mParams->mMaxZoom, GetDefaultCameraParam(to)->mZoom,
                                     TerrainCameraTweakTool::kMinimumInterpStiffness, seconds);
    if (minTilt && maxTilt && minZoom && maxZoom)
        mTrackState--;
}

bool ESimsCam::IsCameraCloseToGround(EVec3 pos)
{
    f32 height = 0.0f;
    EVec3 from(pos);
    from.z = 0.0f;
    if (ERLevel::FindOuterLotIntersectionDown(from, 1000.0f, height, &mTargetHit)) {
        mHeightOverWater = height;
        if (height > pos.z)
            return true;
        if (height > 0.0f) {
            if (__builtin_fabsf(pos.z - height) < TerrainCameraTweakTool::kMinimumCameraHeight)
                return true;
        } else if (pos.z < TerrainCameraTweakTool::kMinimumCameraHeight + WaterCameraTweakTool::s_heightWaterOffset) {
            return true;
        }
    }
    return false;
}

// Moves the eye's height from `z` towards where it should be over the ground or the water.
void ESimsCam::InterpolateSmoothCameraHeight(EVec3 &eye, f32 z, CameraParameters &params)
{
    f32 seconds = GetCameraSeconds();
    if (IsCameraCloseToGround(eye)) {
        f32 height = z;
        f32 speed = TerrainCameraTweakTool::kMinimumInterpStiffness;
        if (mHeightOverWater > eye.z) {
            speed *= 5.0f;
            eye.z = mHeightOverWater + 1.5f * TerrainCameraTweakTool::kMinimumCameraHeight;
        } else if (mHeightOverWater > 0.0f) {
            eye.z = mHeightOverWater + TerrainCameraTweakTool::kMinimumCameraHeight;
        } else if (IsSimOnWater(0)) {
            f32 part = 0.05f * seconds;
            eye.z = part * (1.75f + TerrainCameraTweakTool::kMinimumCameraHeight) + (1.0f - part) * z;
        } else {
            f32 part = 0.5f * seconds;
            eye.z = part * TerrainCameraTweakTool::kMinimumCameraHeight + (1.0f - part) * z;
        }
        InterpolateSmooth(&height, eye.z, speed, seconds);
        eye.z = height;
    } else {
        f32 height = z;
        f32 speed;
        f32 scale = 0.5f;
        if (IsCameraOnWater() && IsSimOnWater(0)) {
            speed = params.mTilt + TerrainCameraTweakTool::kMinimumInterpStiffness
                - WaterCameraTweakTool::s_minShallowWaterTilt >? TerrainCameraTweakTool::kMinimumInterpStiffness;
            eye.z = seconds * (1.75f + TerrainCameraTweakTool::kMinimumCameraHeight) + (1.0f - seconds) * z;
        } else if (params.mTilt < TerrainCameraTweakTool::kTiltForLandStiffness) {
            speed = TerrainCameraTweakTool::kMinimumInterpStiffness;
        } else {
            speed = params.mTilt + TerrainCameraTweakTool::kMinimumInterpStiffness
                - TerrainCameraTweakTool::kTiltForLandStiffness;
        }
        InterpolateSmooth(&height, eye.z, scale * speed, seconds);
        eye.z = height;
    }
}

// Wii: getPersonDirection, as in SAnimator2Route.cpp.
inline f32 SAnimator2::getPersonDirectionInline()
{
    f32 direction = (f32)mPerson->mVars[1] - 2.0f;
    direction *= -0.7853982f;
    if (direction < -3.1415927f)
        direction += 6.2831855f;
    if (direction > 3.1415927f)
        direction -= 6.2831855f;
    return direction;
}

inline f32 ANGLE_RTOD(f32 angle) { return angle * 57.295776f; }

// Without an angle the camera goes behind the player's Sim.
void ESimsCam::ResetPos(f32 angle)
{
    field_0x764 = 0.0f;
    if (angle == 3.4e38f) {
        mTarget = mParams->mStartTarget;
        mUp = mParams->mStartUp;
        mTilt = mParams->mStartTilt;
        f32 direction = 0.0f;
        if (_globals.mPlayerPerson)
            direction = ((SAnimator2 *)_globals.mPlayerPerson->mAnimator)->getPersonDirectionInline();
        if (direction < 0.0f)
            direction += 6.2831855f;
        direction = ANGLE_RTOD(direction);
        mRotAng = mParams->mStartRotAng + direction;
        if (mRotAng > 360.0f)
            mRotAng -= 360.0f;
    } else {
        mTilt = mParams->mStartTilt;
        mRotAng = angle;
    }
    SetZoom(mParams->mStartZoom);
    InteractorModule::Interactor *interactor =
        InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, -1);
    if (interactor) {
        EVec3 pos;
        InteractorModule::GetPersonPosition(&pos, _globals.mPlayerPerson, true, false);
        interactor->SnapToPos(pos);
    }
    UpdateWin();
    CenterOnSelectedSim();
}
