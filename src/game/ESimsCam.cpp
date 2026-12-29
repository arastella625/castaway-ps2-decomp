#include "game/interactor/CameraManager.h"
#include "common/EGlobal.h"
#include "common/EVec2.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/CameraDirector.h"
#include "game/GameData.h"
#include "game/animation/SAnimator2.h"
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

void ESimsCam::SetTarget(const EVec3 &target)
{
    mTarget = target;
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
    CalcEyePosition(eye, mTarget);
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
