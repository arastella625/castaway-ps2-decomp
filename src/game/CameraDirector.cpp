#include "game/CameraDirector.h"
#include "common/EGlobal.h"
#include "common/EVec3.h"
#include "game/animation/SAnimator2.h"
#include "game/interactor/CameraManager.h"
#include "game/simulator/core/Lot.h"
#include "engine/effects/FrameEffectsManager.h"

// Wii: GetFov and ANGLE_DTOR, functions there.
static inline f32 GetFovInline(ESimsCam *camera)
{
    f32 ratio = camera->GetCurZoomRatio();
    return camera->mParams->mMaxFov * ratio + camera->mParams->mMinFov * (1.0f - ratio);
}

// Wii: the camera follows the dummy's first point (or the default matrix), offset by mat (or
// the default matrix again). With neither, it lets go.
void CameraDirector::AttachDummy(ENDummy *dummy, EMat4 *mat)
{
    if (mMode == 2)
        return;
    if (!IsEnabled())
        return;
    if (!dummy && !mat) {
        mDummyMat = 0;
        mOffsetMat = 0;
        return;
    }
    if (dummy)
        mDummyMat = &dummy->mPoints.mData[0].field_0x10; // the first point's matrix
    else
        mDummyMat = (EMat4 *)mDefaultMat;
    if (mat)
        mOffsetMat = mat;
    else
        mOffsetMat = (EMat4 *)mDefaultMat;
    field_0x2c8 = 1;
    field_0x294 = 0.0f;
    mAnim = 0;
    DisableControls();
}

// Wii: stores 1 or 0 by a compare with 1.
void CameraDirector::ForceDisableHud(bool disable)
{
    if (disable == 1) {
        mForceDisableHud = 1;
    } else {
        mForceDisableHud = 0;
    }
}

bool CameraDirector::IsForceDisableHud() const
{
    return mForceDisableHud == 1;
}

// Wii's order. The matrices and vectors have empty constructors; 0xFEACE9CB is the animation
// InitAnim starts with.
CameraDirector::CameraDirector()
{
    ((EMat4 *)mDefaultMat)->Id();
    mCamera = 0;
    mControlFilter = 0;
    field_0x298 = 0;
    InitAnim(0xFEACE9CB);
    mFrameEffects = new FrameEffectsManager;
    mFrameEffects->Init();
    Reset();
}

void CameraDirector::Reset()
{
    Enable();
    EnableControls();
    mState = 0;
    field_0x2b4 = 0;
    field_0x2b8 = 0;
    ((EMat4 *)field_0x140)->Id();
    ((EMat4 *)field_0x100)->Id();
    mCamera = 0;
    field_0x280 = 0.0f;
    field_0x27c = 0.0f;
    field_0x2c0 = 0;
    ((EMat4 *)field_0x80)->Id();
    field_0x288 = 0.0f;
    mDummyMat = 0;
    mOffsetMat = 0;
    field_0x2c4 = 0;
    mAnim = 0;
    mAnimTicks = 0.0f;
    mAnimTime = 0.0f;
    field_0x2c8 = 1;
    mLetterBox = 0;
    field_0x294 = 0.0f;
    mMode = 0;
    field_0x2d0 = 0;
    mFlags = 0;
    mAnimator.StopAllTracks();
    ForceDisableHud(false);
}

void CameraDirector::RegisterCurrentCamera(ESimsCam *camera, bool force)
{
    if ((camera && mCamera != camera) || force) {
        mCamera = camera;
        InitCurrentCamera();
    }
}

#ifdef NON_MATCHING
// 2 of 20 words: the 1 for field_0x2c8 is in v1 in the game and v0 here. Tried: the 1 stored
// first and last, the Wii's order, chained zeros, a local zero, an int return type.
void CameraDirector::InitCurrentCamera()
{
    InitSimsCamera();
    ((EMat4 *)field_0x80)->Id();
    field_0x288 = 0.0f;
    mDummyMat = 0;
    mOffsetMat = 0;
    field_0x294 = 0.0f;
    field_0x2c8 = 1;
    mAnim = 0;
    mAnimTicks = 0.0f;
    mAnimTime = 0.0f;
}
#endif

// Gives the left stick back to the player.
void CameraDirector::EnableControls()
{
    if (mControlFilter && mCamera && _pCtrlMan->GetPlayerMapped()) {
        EController *controller = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
        if (controller) {
            controller->RemoveFilter(mControlFilter);
            mControlFilter = 0;
        }
    }
}

void CameraDirector::SetHoldState(f32 time)
{
    mHoldTime = time;
    mState = 2;
}

void CameraDirector::InitAnim(int character)
{
    mAnimator.Init(character, (eAnimatedObjectType)2, 0);
}

bool CameraDirector::StartAnim(const AnimRef *anim, bool a, bool b)
{
    if (!StartAnim(*(const int *)anim, a, b))
        return false;
    mAnim = anim;
    return true;
}

void CameraDirector::LetterBox(bool on)
{
    if (IsEnabled())
        mLetterBox = on;
}

void CameraDirector::UpdateAnimNoteTrack()
{
    ProcessPropertyEventTags();
}

// Runs the animation's events a whole millisecond at a time, at the game's speed.
void CameraDirector::ProcessPropertyEventTags()
{
    if (mAnim) {
        mAnimTicks += _dt * (GetSimulator()->GetSpeedMultiplier() * 1000.0f);
        int ticks = (int)mAnimTicks;
        mAnimTicks -= ticks;
        if (ticks) {
            ProcessAnimEvents(mAnim, (int)mAnimTime, ticks);
            mAnimTime += ticks;
        }
    }
}

// Wii: TurnOffSocialModeEffects, a function of the file there; inlined on PS2.
static inline void TurnOffSocialModeEffects(FrameEffectsManager *effects)
{
    if (effects) {
        FrameEffect *focus = effects->DepthOfFieldObject();
        if (focus && focus->GetEffectState() != 1)
            focus->Enable(false);
    }
}

// After the intro the game's camera starts from where the director's last one was, level, and
// zoomed all the way in.
bool CameraDirector::ReleaseToGameCamera()
{
    if (mMode == 2 || !IsEnabled())
        return false;
    TurnOffSocialModeEffects(GetFrameEffectsManager());
    if (mCamera && field_0x298) {
        mCamera->mParams->mZoomMode = 0;
        field_0x298 = 0;
    }
    LetterBox(false);
    if (mIntroPlaying && mCamera) {
        EVec3 eye, target, up;
        mCamera->GetPos(eye, target, up);
        up = EVec3(0.0f, 0.0f, 1.0f);
        CalcSimsCam();
        mCamera->SetPos(eye, target, up);
        mCamera->SetZoom(mCamera->mParams->GetMinZoom());
        // Wii: SetInterpolatingFromLotIntroCameraFlag.
        *(int *)((u8 *)mCamera + 0x758) = 1;
        mIntroPlaying = 0;
    }
    ReleaseCurrentCamera();
    return true;
}

FrameEffectsManager *CameraDirector::GetFrameEffectsManager()
{
    return mFrameEffects;
}

// The Sims camera's shake goes too, with its zoom: the closest one.
void CameraDirector::ReleaseCurrentCamera()
{
    Enable();
    EnableControls();
    if (mCamera) {
        mCamera->mParams->mMaxFov = mSavedMaxFov;
        mCamera->mParams->mMinFov = mSavedMinFov;
        mCamera->mParams->field_0x6c = mSavedParam_0x6c;
        mCamera->mParams->field_0x68 = mSavedParam_0x68;
        mCamera->SetUp(EVec3(0.0f, 0.0f, 1.0f));
        mCamera->SetActiveNoiseSetting((CameraNoiseSetting)-1);
        mCamera->SetZoom(mCamera->mParams->GetMinZoom());
    }
    mState = 0;
    field_0x2b4 = 0;
    field_0x2b8 = 0;
    mCamera = 0;
    field_0x280 = 0.0f;
    field_0x27c = 0.0f;
    field_0x2c0 = 0;
    field_0x294 = 0.0f;
    field_0x2c8 = 1;
    mAnim = 0;
    mAnimTicks = 0.0f;
    mAnimTime = 0.0f;
    ((EMat4 *)field_0x80)->Id();
    field_0x288 = 0.0f;
    mDummyMat = 0;
    mOffsetMat = 0;
    ForceDisableHud(false);
}

void CameraDirector::InitSimsCamera()
{
    EVec3 eye;
    EVec3 target;
    EVec3 up;
    mCamera->GetPos(eye, target, up);
    ((EMat4 *)field_0x0)->LookAtPos(eye, target, up);
    mTarget = target;
    mUp = up;
    mCamera->field_0x754 = 0;
    mCamera->field_0x758 = 0;
    mFov = GetFovInline(mCamera) * 0.017453294f;
    mSavedMaxFov = mCamera->mParams->mMaxFov;
    mSavedMinFov = mCamera->mParams->mMinFov;
    mSavedParam_0x6c = mCamera->mParams->field_0x6c;
    mSavedParam_0x68 = mCamera->mParams->field_0x68;
    mSavedTilt = mCamera->GetTilt();
    field_0x278 = 0.5f;
    mCamera->mParams->field_0x6c = 0.6f;
    mCamera->mParams->field_0x68 = 0.5f;
}

// Wii: GetNodeCount, whose TArray may be missing. The controller's own version here would keep
// its address in a register.
static inline int NodeCount(const EAnimController::NodeInfo *info)
{
    return info ? info->GetSize() : 0;
}

bool CameraDirector::StartAnim(int anim, bool a, bool b)
{
    if (!mCamera || mMode == 2 || !IsEnabled())
        return false;
    if (!NodeCount(mAnimator.mNodeInfo))
        return false;
    mAnimator.StopAllTracks();
    mAnim = 0;
    if (!mAnimator.SetTrackAnim((eTrackFlags)1, anim, -1, -1.0f, 0))
        return false;
    mAnimator.SetTrackFrame((eTrackFlags)0x20000, field_0x294, true);
    EVec3 eye, target, up;
    mCamera->GetPos(eye, target, up);
    EMat4 *mat = (EMat4 *)field_0x80;
    mat->LookAtPos(eye, target, up);
    if (field_0x2c8) {
        mat->Id();
        if (mDummyMat) {
            EMat4 product;
            product.Mult4x4(*mat, *mDummyMat);
            *mat = product;
        }
        if (mOffsetMat) {
            EMat4 product;
            product.Mult4x4(*mat, *mOffsetMat);
            *mat = product;
        }
    }
    field_0x2c4 = a;
    mState = 6;
    field_0x2b4 = b ? 2 : 1;
    mHoldTime = 5.0f;
    mAnimTicks = 0.0f;
    mAnimTime = 0.0f;
    DisableControls();
    return true;
}

#ifdef NON_MATCHING
extern f32 _dtlim15; // 0x57B2E0  Wii's name: the frame time, at most a fifteenth of a second

// Wii: a function; inlined on PS2. The player takes the camera back by moving either stick, in
// the mode that allows it.
bool CameraDirector::CheckCancelled()
{
    if (mMode != 1 || !IsEnabled())
        return false;
    EController *controller = 0;
    if (_pCtrlMan->GetPlayerMapped())
        controller = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    if (controller
        && (controller->StickMoved(0, 0.2f, mControlFilter) || controller->StickMoved(1, 0.2f, mControlFilter)))
        return true;
    return false;
}

// Wii: ExecutingTrackIsLooping. The controller's own version here compiles to a compare.
static inline bool IsLooping(EAnimController &animator)
{
    return animator.mMainTrack != -1 && !animator.mTracks[animator.mMainTrack].field_0x11;
}

// Wii: written out at both places. The dummy's matrix, then the offset's.
inline void CameraDirector::ResetFromDummy()
{
    EMat4 *mat = (EMat4 *)field_0x80;
    mat->Id();
    if (mDummyMat) {
        EMat4 product;
        product.Mult4x4(*mat, *mDummyMat);
        *mat = product;
    }
    if (mOffsetMat) {
        EMat4 product;
        product.Mult4x4(*mat, *mOffsetMat);
        *mat = product;
    }
}

// 14 of 299 words: in case 3 the two copies of the product into the matrix load two rows, store
// two, then go row by row in v0 and v1, where ours load all four first. The game's second pointer
// looks like one the compiler couldn't trace to `this`. Tried: the copies written out, one
// product for both, a pointer taken before CopyMat4 and set again after it, an inline that takes
// references, one that returns the product.
void CameraDirector::Update()
{
    if (IsInControl() && CheckCancelled() && mState != 7) {
        mMode = 2;
        if (mCamera && IsEnabled()) {
            CalcCancelCam();
            field_0x2d0 = 0;
            SetUpInterpCamera(5.0f, kCamDirInterp0);
            field_0x294 = 0.0f;
            DisableControls();
        }
    }
    switch (mState) {
    case 3: // follow the matrix
        if (mCamera) {
            EMat4 mat;
            CopyMat4(&mat, *(EMat4 *)field_0x80);
            EVec3 eye, target, up;
            mat.GetLookAtPos(eye, target, up);
            mCamera->SetPos(eye, target, up);
            SetFOV(field_0x288);
            mState = 1;
            if (field_0x2c8)
                ResetFromDummy();
        }
        break;
    case 7: // back to the player's camera
        if (mCamera)
            mCamera->SetActiveNoiseSetting((CameraNoiseSetting)0);
        if (field_0x2d0)
            CalcCancelCam();
    case 4:
        if (!field_0x2c0) {
            ReleaseCurrentCamera();
            break;
        }
    case 5:
        if (!field_0x2c0) {
            mState = 1;
            if (field_0x2c8)
                ResetFromDummy();
            break;
        }
        field_0x2c0 = Interp();
        break;
    case 6: // an animation
        UpdateCameraPosAndFOV();
        if (mAnimator.IsTrackAnimComplete((eTrackFlags)0x20000)) {
            mState = 1;
            if (!IsLooping(mAnimator))
                mAnimator.StopAllTracks();
            field_0x294 = 0.0f;
            mAnim = 0;
        }
        break;
    case 1: // locked, until there is a state to go on with
        if (mAnimator.IsTrackValid((eTrackFlags)0x20000))
            UpdateCameraPosAndFOV();
        if (field_0x2b4) {
            mState = field_0x2b4;
            field_0x2b4 = 0;
        }
        break;
    case 2: // hold for a time, which stands still with the simulator
        if (mHoldTime > 0.0f) {
            if (GetSimulator() && GetSimulator()->field_0xd4)
                break;
            mHoldTime -= _dtlim15;
            if (mHoldTime < 0.0f) {
                ReleaseCurrentCamera();
                mState = 0;
            }
        }
        break;
    }
    if (mState)
        UpdateAnimNoteTrack();
}
#endif
