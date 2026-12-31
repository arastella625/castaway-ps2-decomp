#include "game/interactor/CameraManager.h"
#include "common/EGlobal.h"
#include "common/EVec2.h"
#include "game/ESimsCamMath.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/CameraDirector.h"
#include "game/GameData.h"
#include "game/animation/SAnimator2.h"
#include "game/animation/TweakTools.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/RayManipulator.h"
#include "game/level/EIStaticModel.h"
#include "game/simulator/core/cXObject.h"

// Wii: RayInteractor. Only what GetCursorPos reads.
class RayInteractorFront {
public:
    u8 pad_0x0[0x15c];
    EVec3 mCameraRotationPoint; // 0x15c  Wii: GetCameraRotationPoint
};

// Wii: BlendFloat, with the sum the other way round from CameraManager.h's, as in PlumbBob.cpp.
static inline f32 BlendFloatFrom(f32 t, f32 a, f32 b)
{
    return a + t * (b - a);
}

SimsCameraParameters::SimsCameraParameters()
    : field_0x0(0.2f), field_0x4(1.0f), field_0x8(5.0f), field_0xc(3.0f), field_0x10(10.0f),
      field_0x14(5.0f), field_0x18(3.0f), field_0x1c(3.0f),
      mMinZoom(TerrainCameraTweakTool::kHomeLotSimCamMinZoom),
      mMaxZoom(TerrainCameraTweakTool::kHomeLotSimCamMaxZoom), field_0x28(2.25f), field_0x2c(4.0f),
      mMinZoomAlt(TerrainCameraTweakTool::kPetPlazaLotPetCamMinZoom),
      mMaxZoomAlt(TerrainCameraTweakTool::kPetPlazaLotPetCamMaxZoom),
      mMinTilt(TerrainCameraTweakTool::kMinimumTilt), mMaxTilt(TerrainCameraTweakTool::kMaximumTilt),
      mMinTiltAlt(24.5f), mMaxTiltAlt(40.0f), field_0x48(0.0f, 0.2f, 1.4f), field_0x54(4.0f),
      field_0x58(10.0f), mMinFov(55.0f), mMaxFov(65.0f), mFarPlane(1000.0f), field_0x68(1.0f),
      field_0x6c(1.5f), field_0x70(70.0f), field_0x74(100.0f), field_0x78(0.8f), field_0x7c(1.5f),
      field_0x80(0.8f), field_0x84(1.0f), mLookatHeight(1.25f), mLookatHeightAlt(0.3f),
      mScreenLeft(0.15f), mScreenTop(0.6f), mScreenRight(0.85f), mScreenBottom(0.8f),
      mStartRotAng(90.0f), field_0xac(EVec3(0.0f, 0.0f, 0.0f)), mStartTarget(EVec3(1.0f, 0.0f, 0.0f)),
      mStartUp(EVec3(0.0f, 0.0f, 1.0f))
{
    field_0x1b4 = 0;
    mZoomMode = 0;
    mStartTilt = mMinTilt;
    mStartZoom = mMinZoom;
    SetNoise(4, 3.0f, 2);
    SetNoise(5, 0.05f, 2);
    SetNoise(6, 0.05f, 2);
    SetNoise(0, 10.0f, 3);
    SetNoise(1, 0.05f, 3);
    SetNoise(1, 0.05f, 3); // BUG: the second one is probably meant for 3, which has none
    SetNoise(2, 0.05f, 3);
}

// The Quads and the two objects of other classes are built by hand: their fields here are raw
// storage.
ESimsCam::ESimsCam()
{
    ::new ((void *)mWindow) E3DWindow;
    new ((void *)mNoiseAnimator) EAnimController;
    new ((void *)mQuads[0]) Quad;
    new ((void *)mQuads[1]) Quad;
    mControllerFilter = 0;
    mParams = &s_params;
    field_0x684 = EVec3(0.0f);
    field_0x690 = EVec3(0.0f);
    field_0x69c = EVec3(0.0f);
    field_0x6b8 = 0.0f;
    field_0x6bc = 0.0f;
    field_0x6f0 = 0;
    field_0x744 = 1;
    field_0x748 = 0;
    mNoise = kCameraNoiseNone;
    mNoiseAnims[0] = 0x880340C4;
    mNoiseAnims[1] = 0xFF047052;
    mNoiseAnims[2] = 0x660D21E8;
    mNoiseAnims[3] = 0x110A117E;
    mNoiseAnims[4] = 0x6FFE7E2E;
    mNoiseAnims[5] = 0x6F8552F4;
    mNoiseAnims[6] = 0xAD04DB0A;
    ((EAnimController *)mNoiseAnimator)->Init(0xFEACE9CB, (eAnimatedObjectType)2, 0);
    mSimHeightOverWater = 0.0f;
    mHeightOverWater = 0.0f;
    field_0x6a8 = 0.0f;
    field_0x73c = 0;
    field_0x740 = 1;
    field_0x754 = 0;
    field_0x758 = 0;
    field_0x760 = 1;
    field_0x764 = 0.0f;
    mEyeAdjusted = 0;
}

void ESimsCam::SetTarget(const EVec3 &target)
{
    mTarget = target;
}

// How far the zoom is from the nearest, 0 to 1.
float ESimsCam::GetCurZoomRatio() const
{
    f32 range = mParams->GetMaxZoom() - mParams->GetMinZoom();
    f32 ratio = (mZoom - mParams->GetMinZoom()) / range;
    return ratio >= 0.0f ? ratio <? 1.0f : 0.0f;
}

float ESimsCam::GetFarPlane() const
{
    return mParams->mFarPlane;
}

float ESimsCam::GetFov()
{
    float ratio = GetCurZoomRatio();
    return mParams->mMaxFov * ratio + mParams->mMinFov * (1.0f - ratio);
}

void ESimsCam::ForceFullScreenViewport()
{
    SetWinPos(*GetWin());
    TRect<float> rect;
    rect.left = 0.0f;
    rect.top = 0.0f;
    rect.right = 1.0f;
    rect.bottom = 1.0f;
    GetWin()->SetViewport(rect);
}

// Nothing changes while the camera director has the camera.
void ESimsCam::SetMode(CameraMode mode)
{
    if (_globals.mCameraDirector && _globals.mCameraDirector->IsInControl())
        return;
    if (mode == kModePrevious)
        mode = mPrevMode;
    mPrevMode = mMode;
    mMode = mode;
}

// Turns the camera to one of the four sides. Each quarter keeps its lower end, but the tests
// leave a degree between one quarter and the next, and an angle there goes to 0.
void ESimsCam::AlignCameraToWorld()
{
    float angle = mRotAng;
    float side;
    if (angle >= 0.0f && angle <= 89.0f)
        side = 0.0f;
    else if (angle >= 90.0f && angle <= 179.0f)
        side = 90.0f;
    else if (angle >= 180.0f && angle <= 269.0f)
        side = 180.0f;
    else if (angle >= 270.0f && angle <= 360.0f)
        side = 270.0f;
    else
        side = 0.0f;
    SetRotAng(side);
}

int ESimsCam::IsCameraOnWater()
{
    return mHeightOverWater < 0.0f;
}

void ESimsCam::ForceTarget(const EVec3 &pos)
{
    EVec3 eye;
    mTarget = pos;
    CalcEyePosition(eye, GetAimedAt());
    ForcePosition(eye, pos, mUp);
}

int ESimsCam::PointOffScreen(const EVec3 &point)
{
    return PointOutsideScreenRect(point, mParams->mScreenLeft, mParams->mScreenTop,
        mParams->mScreenRight, mParams->mScreenBottom);
}

// Bit 0 is off the left, 1 the right, 2 the top and 3 the bottom.
int ESimsCam::PointOutsideScreenRect(const EVec3 &point, float left, float top, float right,
    float bottom)
{
    EVec2 screen;
    GetWin()->TransformToScreen(point, screen);
    int sides = 0;
    if (screen.x < left)
        sides |= 1;
    if (screen.x > right)
        sides |= 2;
    if (screen.y < top)
        sides |= 4;
    if (screen.y > bottom)
        sides |= 8;
    return sides;
}

void ESimsCam::GetObjectPosition(EVec3 *pos, cXObject *object) const
{
    *pos = EVec3(0.0f, 0.0f, 0.0f);
    if (object) {
        EIStaticModel *model = (EIStaticModel *)object->GetISimInstance();
        if (model) {
            EMat4 mat;
            model->GetOrient(mat);
            *pos = *(EVec3 *)mat.m[3];
        }
    }
}

// The object's up axis, 0 0 1 with no object.
void ESimsCam::GetObjectOrientation(EVec3 *dir, cXObject *object) const
{
    *dir = EVec3(0.0f, 0.0f, 1.0f);
    if (object) {
        EIStaticModel *model = (EIStaticModel *)object->GetISimInstance();
        if (model) {
            EMat4 mat;
            model->GetOrient(mat);
            *dir = *(EVec3 *)mat.m[2];
        }
    }
}

bool ESimsCam::CursorNotActive()
{
    InteractorModule::Interactor *interactor
        = InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, -1);
    if (interactor && interactor->EitherStickCentered())
        return true;
    return false;
}

void ESimsCam::UpdateStaticCamera(const EVec3 &a, const EVec3 &b)
{
    mStaticEye = a;
    mStaticTarget = b;
}

int ESimsCam::SetControllerFilterId(u32 id)
{
    mControllerFilter = id;
    return 1;
}

int ESimsCam::ClearControllerFilterId()
{
    mControllerFilter = 0;
    return 1;
}

float ESimsCam::ReadControllerZoom()
{
    EController *pad = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    return pad->GetStick(1, 1, mControllerFilter);
}

float ESimsCam::ReadControllerRotation()
{
    EController *pad = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    return pad->GetStick(1, 0, mControllerFilter);
}

float ESimsCam::ReadPlayerControllerRotationX()
{
    EController *pad = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    return pad->GetStick(0, 0, mControllerFilter);
}

ESimsCam::CameraParam *ESimsCam::GetDefaultCameraParam(eCameraParamIdx index)
{
    return &s_defaultParams[index];
}

// Not matching: 30 of 41 words differ (the game has 37). The game keeps mParams and its mode in
// registers from GetMaxZoom to GetMinZoom; here the second call loads both again. Tried: the
// getters as if, ternary, switch and a local set first; both ranges read through one pointer;
// the clamp as if, ternary and <?; and Wii's ApplyZoom(0) inlined, which leaves a subtraction.
#ifdef NON_MATCHING
void ESimsCam::SetZoom(f32 zoom)
{
    mZoom = zoom;
    f32 max = mParams->GetMaxZoom();
    mZoom = mZoom < mParams->GetMinZoom() ? mParams->GetMinZoom() : mZoom <? max;
    if (mMode != kModeStatic)
        mTilt = CalcTiltFromZoom(mZoom);
}
#endif

// Where the player points: the ray's hit for the ray interactors (types 1 and 3 to 7), or the
// interactor's own place.
EVec3 ESimsCam::GetCursorPos()
{
    using namespace InteractorModule;
    EVec3 pos(0.0f);
    Interactor *interactor = InteractorManager::GetSingleton()->GetPlayerInteractor(0, -1);
    if (interactor) {
        InteractorManager *manager = InteractorManager::GetSingleton();
        int type = manager->GetPlayerInteractorType(0);
        switch (type) {
        case 1: {
            RayInteractorFront *ray = (RayInteractorFront *)manager->GetPlayerInteractor(0, 1);
            if (ray)
                pos = ray->mCameraRotationPoint;
            break;
        }
        case 3:
        case 4:
        case 5:
        case 6:
        case 7: {
            RayManipulator *ray = (RayManipulator *)manager->GetPlayerInteractor(0, type);
            if (ray)
                pos = *(EVec3 *)((u8 *)ray + 0xbc);
            break;
        }
        default:
            pos = *interactor->GetPosOutOfLine();
            break;
        }
    }
    pos.z = mParams->GetLookatHeight();
    return pos;
}

// Plays a shake unless the one playing has a higher priority. Author mode has none.
void ESimsCam::SetActiveNoiseSetting(CameraNoiseSetting setting)
{
    if (setting == mNoise)
        return;
    if (setting == kCameraNoiseNone || _gd.IsAuthorMode()) {
        mNoise = kCameraNoiseNone;
        return;
    }
    if (mNoise != kCameraNoiseNone
        && mParams->mNoisePriority[setting] < mParams->mNoisePriority[mNoise])
        return;
    mNoise = setting;
    if (mParams->mNoiseEnabled[setting] && mNoiseAnims[setting]) {
        EAnimController *animator = (EAnimController *)mNoiseAnimator;
        if (animator->GetTrackAnimId((eTrackFlags)1) != mNoiseAnims[mNoise]) {
            animator->StopAllTracks();
            animator->SetTrackAnim((eTrackFlags)1, mNoiseAnims[mNoise], -1, -1.0f, 0);
        }
    }
}

CameraManager *CameraManager::GetSingleton()
{
    if (s_pSingleton == 0)
        s_pSingleton = new CameraManager;
    return s_pSingleton;
}

ESimsCam *CameraManager::GetCamera() const
{
    return mCamera;
}

float ESimsCam::GetCursorSpeed() const
{
    f32 range = mParams->GetMaxZoom() - mParams->GetMinZoom();
    f32 ratio = (mZoom - mParams->GetMinZoom()) / range;
    return BlendFloatFrom(ratio, mParams->field_0x54, mParams->field_0x58);
}

float ESimsCam::GetCursorLimitTopWidth() const
{
    f32 range = mParams->GetMaxZoom() - mParams->GetMinZoom();
    f32 ratio = (mZoom - mParams->GetMinZoom()) / range;
    return s_newControlParms.mLimitTopWidthMin
        + ratio * (s_newControlParms.mLimitTopWidthMax - s_newControlParms.mLimitTopWidthMin);
}

float ESimsCam::GetCursorLimitDepth() const
{
    f32 range = mParams->GetMaxZoom() - mParams->GetMinZoom();
    f32 ratio = (mZoom - mParams->GetMinZoom()) / range;
    return s_newControlParms.mLimitDepthMin
        + ratio * (s_newControlParms.mLimitDepthMax - s_newControlParms.mLimitDepthMin);
}

// Sets the zoom that gives this field of view, the other way round from GetFov.
void ESimsCam::SetFov(f32 fov)
{
    f32 zoomRange = mParams->GetMaxZoom() - mParams->GetMinZoom();
    f32 fovRange = mParams->mMaxFov - mParams->mMinFov;
    mZoom = ((fov - mParams->mMinFov) * zoomRange + mParams->GetMinZoom() * fovRange) / fovRange;
}

float ESimsCam::CalcTiltFromZoom(f32 zoom) const
{
    f32 ratio = (zoom - mParams->GetMinZoom()) / (mParams->GetMaxZoom() - mParams->GetMinZoom());
    ratio *= mParams->GetMaxTilt() - mParams->GetMinTilt();
    return ratio + mParams->GetMinTilt();
}

f32 ESimsCam::GetZoomBasedHeightOffset(f32 zoom)
{
    if (zoom == 0.0f)
        zoom = mActual.mZoom;
    if (zoom >= TerrainCameraTweakTool::kHomeLotSimCamMinZoom)
        return 0.0f;
    if (zoom < TerrainCameraTweakTool::kHomeLotSimCamMinZoomForHeightOffset)
        return TerrainCameraTweakTool::kZoomBasedHeightOffset;
    f32 ratio = (zoom - TerrainCameraTweakTool::kHomeLotSimCamMinZoomForHeightOffset)
        / (TerrainCameraTweakTool::kHomeLotSimCamMinZoom - TerrainCameraTweakTool::kHomeLotSimCamMinZoomForHeightOffset);
    return (1.0f - ratio) * TerrainCameraTweakTool::kZoomBasedHeightOffset;
}

// Not matching: 14 of 55 words differ (the game has 55). The game leaves the cleared z out of the
// second length and copies the sum before its square root; here z is added. Tried: MagXY, the sum
// as a local, the root through a separate result or a reference, cosine inside the call. Without z
// (or with -ffast-math) only the copy is missing: 54 words, 33 of them off by registers.
#ifdef NON_MATCHING
f32 ESimsCam::CalcPitch(const EVec3 &direction)
{
    f32 length = Mag(direction);
    if (length < 0.00001f)
        return 0.0f;
    EVec3 flat(direction);
    flat.z = 0.0f;
    f32 cosine = Mag(flat) / length;
    f32 angle = acosf(cosine);
    if (direction.z > 0.0f)
        angle = 6.2831855f - angle;
    return angle;
}
#endif

// The angle of a direction on the ground, 0 to 2 pi, from the x axis.
f32 ESimsCam::CalcZAxisTheta(const EVec3 &direction)
{
    EVec3 flat(direction);
    flat.z = 0.0f;
    NormalizeFlat(flat);
    f32 cosine = flat.x;
    if (cosine > 1.0f)
        cosine = 1.0f;
    if (cosine < -1.0f)
        cosine = -1.0f;
    f32 angle = acosf(cosine);
    if (flat.y < 0.0f)
        angle = 6.2831855f - angle;
    return angle;
}
