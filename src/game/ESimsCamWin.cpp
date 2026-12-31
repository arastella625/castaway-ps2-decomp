#include "game/interactor/CameraManager.h"
#include "common/EGlobal.h"
#include "engine/graphics/E3DWindow.h"
#include "game/CameraDirector.h"
#include "game/ESimsCamMath.h"
#include "game/animation/SAnimator2.h"
#include "game/simulator/core2/cXPerson.h"

// Points the window from the eye at the target. The director's shots snap to their numbers; in play
// the ones in use move towards the ones aimed at first, or an object is followed.
void ESimsCam::SetWinPos(E3DWindow &window)
{
    if (_globals.mCameraDirector && _globals.mCameraDirector->IsInControl()) {
        SnapActualCameraParamsToTarget();
        EVec3 eye = ApplyNoise(mEye, mActual.mTarget, mUp);
        window.SetLookAt(eye, mActual.mTarget, mUp);
    } else {
        EVec3 facing;
        switch (field_0x738) {
        case 0:
        default:
            if (!_globals.mCameraDirector->IsInSocialModePlayerControlledCameraMode() && mMode == 1) {
                if (mSimHeightOverWater > 0.0f) {
                    if (!mEyeAdjusted)
                        mTarget.z = mSimHeightOverWater + mParams->GetLookatHeight()
                            + ZoomBasedHeightOffset(mActual.mZoom);
                } else if (_globals.mPlayerPerson) {
                    SAnimator *animator = (SAnimator *)_globals.mPlayerPerson->mAnimator;
                    if (animator) {
                        EVec3 head;
                        animator->GetBonePos((SAnimator::BoneIdx)2, head);
                        f32 part = 1.0f - (mParams->GetLookatHeight() - head.z) / mParams->GetLookatHeight();
                        mTarget.z = 0.4f <= mParams->GetLookatHeight() * part ? mParams->GetLookatHeight() * part : 0.4f;
                    }
                } else {
                    mTarget.z = mSimHeightOverWater + mParams->GetLookatHeight();
                }
                InterpolateActualCameraParamsToTarget(GetCameraSeconds());
                CalcAndAdjustEyePosition(mEye, mActual);
            } else if (mMode == kModeStatic) {
                InterpolateActualCameraParamsToTarget(_dt);
                CalcEyePositionBluePrintMode(mEye, mActual);
            } else if (mMode == 2) {
                InterpolateActualCameraParamsToTarget(GetCameraSeconds());
                CalcEyePositionRayInteractorMode(mEye, mActual);
            } else {
                InterpolateActualCameraParamsToTarget(GetCameraSeconds());
                CalcEyePosition(mEye, mActual);
            }
            break;
        case 1:
            GetObjectPosition(&mTarget, (cXObject *)field_0x6e8);
            SnapActualCameraParamsToTarget();
            CalcEyePosition(mEye, mActual);
            break;
        case 2:
            GetObjectPosition(&mEye, (cXObject *)field_0x6e8);
            GetObjectOrientation(&facing, (cXObject *)field_0x6e8);
            mTarget = mEye + facing;
            SnapActualCameraParamsToTarget();
            break;
        case 3:
            GetObjectPosition(&mEye, (cXObject *)field_0x6e8);
            GetObjectPosition(&mTarget, (cXObject *)field_0x6ec);
            SnapActualCameraParamsToTarget();
            break;
        case 4:
            break;
        }
        EVec3 forward(NormalizeNew(mActual.mTarget - mEye));
        EVec3 eye = ApplyNoise(mEye, mEye + forward, mUp);
        window.SetLookAt(eye, mEye + forward, mUp);
    }
}

// Halves the way from the target to the eye six times for the furthest spot the camera may be over.
// Parked, 0x30A898: 11 of 442 words. All but one are the order in which `found` and `legal` are
// cleared among the addresses kept on the stack before the loop: the game has found, an address,
// legal, and with that two stack slots change places. Tried: every order of the four declarations,
// legal set from low, found set by an int, the point given straight to the search.
#ifdef NON_MATCHING
extern "C" f32 sinf(f32 x);
extern "C" f32 cosf(f32 x);
f32 LibSqrtf(f32 x) __asm__("sqrtf");

bool InterpolateSmooth(EVec3 *value, const EVec3 &to, f32 speed, f32 seconds) __asm__("InterpolateSmooth__H1Z5EVec3_PX01RCX01ff_b");

// Wii's name; inlined on PS2. The zoom and the tilt that go with it, in degrees, that put the eye this
// far from the target on the ground.
inline void ESimsCam::FindZoomTiltFromHorizontalDistance(f32 distance, f32 &zoom, f32 &tilt)
{
    if (distance <= mParams->GetMinZoom()) {
        zoom = distance;
        tilt = 0.0f;
        return;
    }
    zoom = distance;
    tilt = ANGLE_DTOR(CalcTiltFromZoom(distance));
    f32 error = distance - zoom * cosf(tilt);
    u32 tries = 0;
    while (CallFabsf(error) > 0.001f && tries < 6) {
        tries++;
        zoom = zoom + error;
        tilt = ANGLE_DTOR(CalcTiltFromZoom(zoom));
        error = distance - zoom * cosf(tilt);
    }
    tilt = ANGLE_RTOD(tilt);
}

void ESimsCam::FindLegalCameraPosition(EVec3 &eye, EVec3 &target)
{
    if (target.MagSq() == 0.0f && eye.MagSq() == 0.0f)
        return;
    EVec3 direction = target - eye;
    direction.z = 0.0f;
    f32 distance = MagXY(direction);
    NormalizeFlat(direction);
    EVec3 from(eye);
    from.z = 0.0f;
    f32 low = 0.0f;
    f32 high = 1.0f;
    f32 legal = 0.0f;
    bool found = false;
    for (u32 i = 0; i < 6; i++) {
        f32 middle = (low + high) * 0.5f;
        EVec3 pos = from + (middle * distance) * direction;
        f32 height;
        if (ERLevel::FindOuterLotIntersectionDown(pos, 1000.0f, height, &mLegalHits[i])) {
            bool ok = !IsCameraIllegalFlagSet(mLegalHits[i].mSurface);
            if (ok) {
                high = middle;
                found = true;
                legal = high;
            } else {
                low = middle;
            }
        } else {
            low = middle;
        }
    }
    if (legal == 0.0f || !found)
        legal = 1.0f - 1.0f / distance;
    f32 zoom;
    f32 tilt;
    FindZoomTiltFromHorizontalDistance((1.0f - legal) * distance, zoom, tilt);
    if (zoom < 1.0f)
        zoom = 1.0f;
    f32 height;
    if (mMode == 2 && zoom < 4.0f) {
        zoom = 4.0f;
        height = 3.4f;
    } else {
        height = zoom * sinf(ANGLE_DTOR(tilt));
    }
    direction *= LibSqrtf(zoom * zoom - height * height);
    EVec3 offset = -direction;
    offset.z = height;
    f32 seconds = GetCameraSeconds();
    EVec3 pos = target + offset;
    f32 close = 0.0f;
    if (IsCameraCloseToGround(pos)) {
        if (mHeightOverWater > pos.z && mHeightOverWater > 0.0f)
            pos.z = mHeightOverWater + 1.5f * TerrainCameraTweakTool::kMinimumCameraHeight;
        else if (mHeightOverWater > 0.0f)
            pos.z = mHeightOverWater + TerrainCameraTweakTool::kMinimumCameraHeight;
        else
            pos.z = TerrainCameraTweakTool::kMinimumCameraHeight;
        close = 1.0f;
    } else if (pos.z < TerrainCameraTweakTool::kMinimumCameraHeight) {
        pos.z = TerrainCameraTweakTool::kMinimumCameraHeight;
    }
    pos.z += GetZoomBasedHeightOffset(zoom);
    f32 speed = Mag(mEye - pos);
    InterpolateSmooth(&mEye, pos, speed >= 0.25f ? speed <? 7.5f : 0.25f, seconds);
    if (close != 0.0f) {
        f32 z = mEye.z;
        InterpolateSmooth(&z, pos.z, 7.5f, seconds);
        mEye.z = z;
    }
    if (mSimHeightOverWater > 0.0f)
        mTarget.z = mSimHeightOverWater + mParams->GetLookatHeight() + GetZoomBasedHeightOffset(zoom);
}
#endif
