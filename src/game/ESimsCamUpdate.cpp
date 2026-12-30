#define CTILEPT_DECLARE_ONLY
#include "game/interactor/CameraManager.h"
#include "common/EGlobal.h"
#include "engine/graphics/E3DWindow.h"
#include "game/CameraDirector.h"
#include "game/animation/SAnimator2.h"
#include "game/animation/TweakTools.h"
#include "game/interactor/InteractorManager.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core2/cXPerson.h"

extern f32 _dt; // 0x49FDC4

// Wii: InterpolateSmooth, in an unnamed namespace there. Moves a value towards another one.
template <class T>
bool InterpolateSmooth(T *value, const T &to, f32 speed, f32 seconds); // 0x33FE00 for EVec3

f32 SimsCameraParameters::GetMinZoomOutOfLine() const
{
    return GetMinZoom();
}

f32 SimsCameraParameters::GetMinTiltOutOfLine() const
{
    return GetMinTilt();
}

bool ESimsCam::IsSimOnWater(u16 surface)
{
    u32 kind = surface & 0xf;
    if (kind >= 10 && kind <= 12)
        return true;
    if (mSimHeightOverWater < -WaterCameraTweakTool::s_heightWaterOffset)
        return true;
    return false;
}

bool ESimsCam::IsCameraIllegalFlagSet(u16 flags)
{
    return (flags & 0xe000) == 0x2000;
}

// Moves the eye out of a place where the camera may not be. Returns whether it did.
bool ESimsCam::AdjustEyePositionForNoCameraZone(EVec3 &eye, EVec3 &target, bool a)
{
    f32 height;
    if (ERLevel::FindOuterLotIntersectionDown(eye, 1000.0f, height, &mEyeHit)) {
        if (IsCameraIllegalFlagSet(mEyeHit.mSurface)) {
            if (!a)
                return false;
            FindLegalCameraPosition(eye, target);
            mEyeAdjusted = true;
        } else {
            f32 seconds = _dt;
            seconds = seconds >= 0.0f ? seconds <? 0.25f : 0.0f;
            f32 z = mEye.z;
            InterpolateSmooth(&mEye, eye, 7.5f, seconds);
            mEye.z = z;
            mEyeAdjusted = false;
            return false;
        }
    } else {
        if (!a)
            return false;
        FindLegalCameraPosition(eye, target);
        mEyeAdjusted = true;
    }
    return true;
}

// Wii's name; inlined on PS2.
inline void ESimsCam::SetTrackSimCameraState(cXPerson *person)
{
    if (!_globals.mEnableUnevenTerrain)
        return;
    bool simOnWater = IsSimOnWater(((ESim *)person->mESimPerson)->mSurface);
    bool cameraOnWater = mHeightOverWater < 0.0f;
    if (cameraOnWater && simOnWater) {
        if (mTrackState != 6)
            mTrackState = 7;
    } else if (simOnWater) {
        if (mTrackState != 2)
            mTrackState = 3;
    } else {
        mTrackState = GetStateFromFlag(mTargetHit.mSurface, false);
    }
}

void ESimsCam::UpdateTrackSimCameraState(SAnimator2 *, cXPerson *person, EVec3)
{
    SetTrackSimCameraState(person);
    switch (mTrackState) {
    case 0:
        break;
    case 1:
        TransitionToCameraParams((eCameraParamIdx)0, (eCameraParamIdx)1);
        break;
    case 3:
        TransitionToCameraParams((eCameraParamIdx)2, (eCameraParamIdx)3);
        break;
    case 5:
        TransitionToCameraParams((eCameraParamIdx)4, (eCameraParamIdx)5);
        break;
    case 7:
        TransitionToCameraParams((eCameraParamIdx)6, (eCameraParamIdx)7);
        break;
    case 9:
        TransitionToCameraParams((eCameraParamIdx)8, (eCameraParamIdx)9);
        break;
    case 11:
        TransitionToCameraParams((eCameraParamIdx)10, (eCameraParamIdx)11);
        break;
    case 13:
        TransitionToCameraParams((eCameraParamIdx)12, (eCameraParamIdx)13);
        break;
    case 15:
        TransitionToCameraParams((eCameraParamIdx)14, (eCameraParamIdx)15);
        break;
    }
}

// Whether the player's cursor is off the lot or on a tile with flag 0x10.
bool ESimsCam::IsManipulatorOnIllegalSpot()
{
    InteractorModule::Interactor *interactor =
        InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, -1);
    if (!interactor)
        return false;
    EVec3 pos(*interactor->GetPosOutOfLine());
    CTilePt tile(pos.y, pos.x, 0);
    cFixedWorld *world = GetFixedWorld();
    if (world->OutOfBounds(tile))
        return true;
    if (world->GetFlags(tile) & 0x10)
        return true;
    return false;
}

// Between the two functions with a jump table: the rebuild reads a table up to the first word that
// isn't an entry, and Reset's constant up to the next zero byte.
void ESimsCam::Reset()
{
    SimsCameraParameters params;
    mParams->mMaxFov = params.mMaxFov;
    mParams->mMinFov = params.mMinFov;
    mParams->field_0x6c = params.field_0x6c;
    mParams->field_0x68 = params.field_0x68;
    mTargetHit.Invalidate();
    for (u32 i = 0; i < 6; i++)
        mLegalHits[i].Invalidate();
    mEyeHit.Invalidate();
    mParams->mMinZoom = TerrainCameraTweakTool::kHomeLotSimCamMinZoom;
    mParams->mMaxZoom = TerrainCameraTweakTool::kHomeLotSimCamMaxZoom;
    mParams->mMinZoomAlt = TerrainCameraTweakTool::kHomeLotPetCamMinZoom;
    mParams->mMaxZoomAlt = TerrainCameraTweakTool::kHomeLotPetCamMaxZoom;
    ResetPos(3.4e38f);
}

inline void SimsCameraParameters::Validate()
{
    if (mMaxZoom < mMinZoom + 1.0f)
        mMaxZoom = TerrainCameraTweakTool::kHomeLotSimCamMaxZoom;
    if (mMaxZoomAlt < mMinZoomAlt + 1.0f)
        mMaxZoomAlt = TerrainCameraTweakTool::kHomeLotPetCamMaxZoom;
    mStartTilt = GetMinTiltOutOfLine();
    mStartZoom = GetMinZoomOutOfLine();
}

void ESimsCam::Update()
{
    mParams->Validate();
    if (__builtin_fabsf(field_0x724) > 5000.0f)
        field_0x724 = 0.0f;
    if (CursorNotActive())
        SetActiveNoiseSetting((CameraNoiseSetting)5);
    else
        SetActiveNoiseSetting((CameraNoiseSetting)6);
    if (_globals.mPlayerPerson) {
        SAnimator2 *animator = (SAnimator2 *)_globals.mPlayerPerson->mAnimator;
        if (_globals.mPlayerPerson->mVars[0x11] && animator && animator->IsRouting())
            SetActiveNoiseSetting((CameraNoiseSetting)4);
        else if (mNoise == 4)
            SetActiveNoiseSetting(kCameraNoiseNone);
    }
    if (_globals.mCameraDirector && _globals.mCameraDirector->IsInControl()) {
        UpdateWin();
        return;
    }
    if (!_globals.mCameraDirector->IsInSocialModePlayerControlledCameraMode()) {
        mParams->mZoomMode = 0;
        switch ((int)mMode) {
        case 5:
            GetWin()->SetLookAt(mStaticEye, mStaticTarget, EVec3(0.0f, 0.0f, 1.0f));
            return;
        case 0:
            FollowPlayerInteractor();
            break;
        case 3:
            FollowPlayerInteractor();
            break;
        case 2:
            FollowPlayerInteractor();
            break;
        case 1:
            FollowSimStiff();
            break;
        }
    }
    if (field_0x754 || field_0x758) {
        mMoved = 0;
    } else {
        bool player = HandlePlayerRotation();
        bool rotated = HandleRotation();
        bool zoomed = HandleZoom();
        mMoved = rotated || zoomed || player;
    }
    UpdateWin();
}
