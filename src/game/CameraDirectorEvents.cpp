#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "engine/resource/ERAnim.h"
#include "engine/resource/ResourceTArray.h"
#include "game/CameraDirector.h"
#include "game/animation/TweakTools.h"
#include "game/interactor/CameraManager.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/statemachine/LoadingScreenStateMachine.h"

// Wii's names, in game/unity.
void HandleBloomEvent(const EAnimNote &note, FrameEffectsManager *effects);         // 0x2FCB98
void HandleMotionBlurEvent(const EAnimNote &note, FrameEffectsManager *effects);    // 0x2FCE50
void HandleDepthOfFieldEvent(const EAnimNote &note, FrameEffectsManager *effects);  // 0x2FD008

// Wii: GetFov and ANGLE_DTOR, functions there.
static inline f32 GetFovInline(ESimsCam *camera)
{
    f32 ratio = camera->GetCurZoomRatio();
    return camera->mParams->mMaxFov * ratio + camera->mParams->mMinFov * (1.0f - ratio);
}

// Wii: ESimsCam::Reset, a function; inlined here on PS2 and a copy of its own (ESimsCamUpdate.cpp).
static inline void ResetCamera(ESimsCam *camera)
{
    SimsCameraParameters params;
    camera->mParams->mMaxFov = params.mMaxFov;
    camera->mParams->mMinFov = params.mMinFov;
    camera->mParams->field_0x6c = params.field_0x6c;
    camera->mParams->field_0x68 = params.field_0x68;
    camera->mTargetHit.Invalidate();
    for (u32 i = 0; i < 6; i++)
        camera->mLegalHits[i].Invalidate();
    camera->mEyeHit.Invalidate();
    camera->mParams->mMinZoom = TerrainCameraTweakTool::kHomeLotSimCamMinZoom;
    camera->mParams->mMaxZoom = TerrainCameraTweakTool::kHomeLotSimCamMaxZoom;
    camera->mParams->mMinZoomAlt = TerrainCameraTweakTool::kHomeLotPetCamMinZoom;
    camera->mParams->mMaxZoomAlt = TerrainCameraTweakTool::kHomeLotPetCamMaxZoom;
    camera->ResetPos(3.4e38f);
}

// Runs the Sims camera once from its resting place, to know where it would be, and takes over
// from there. The rebuild checks its constant together with the next function's: the
// game has both, then the zeros before a jump table, and this file has the same.
void CameraDirector::CalcSimsCam()
{
    int state = mState;
    mState = 0;
    ResetCamera(mCamera);
    EVec3 eye, target, up;
    mCamera->GetPos(eye, target, up);
    f32 fov = GetFovInline(mCamera) * 0.017453294f;
    EVec3 oldEye, oldTarget, oldUp;
    ((EMat4 *)field_0x0)->GetLookAtPos(oldEye, oldTarget, oldUp);
    mCamera->SetPos(oldEye, mTarget, mUp);
    mCamera->mParams->mMaxFov = mSavedMaxFov;
    mCamera->mParams->mMinFov = mSavedMinFov;
    mCamera->mParams->field_0x6c = mSavedParam_0x6c;
    mCamera->mParams->field_0x68 = mSavedParam_0x68;
    mCamera->SetCenterNew(false);
    mCamera->ResetPos(3.4e38f);
    mCamera->SetCenterNew(true);
    EVec3 newEye, newTarget, newUp;
    mCamera->GetPos(newEye, newTarget, newUp);
    mCamera->SetPosAndReset(eye, newTarget, newUp);
    mCamera->Update();
    InitSimsCamera();
    mCamera->SetPos(eye, target, up);
    SetFOV(fov);
    mCamera->Update();
    *(EMat4 *)field_0x80 = *(EMat4 *)field_0x0;
    field_0x288 = mFov;
    mState = state;
}

// Wii: InitCurrentCamera, inlined. CameraDirector.cpp has the function.
static inline void StartOver(CameraDirector *director)
{
    director->InitSimsCamera();
    ((EMat4 *)director->field_0x80)->Id();
    director->field_0x288 = 0.0f;
    director->mDummyMat = 0;
    director->mOffsetMat = 0;
    director->field_0x294 = 0.0f;
    director->field_0x2c8 = 1;
    director->mAnim = 0;
    director->mAnimTicks = 0.0f;
    director->mAnimTime = 0.0f;
}

// The same for a camera the player took back.
void CameraDirector::CalcCancelCam()
{
    EVec3 eye, target, up;
    mCamera->GetPos(eye, target, up);
    f32 fov = GetFovInline(mCamera) * 0.017453294f;
    mState = 0;
    field_0x2b8 = 0;
    EVec3 oldEye, oldTarget, oldUp;
    ((EMat4 *)field_0x0)->GetLookAtPos(oldEye, oldTarget, oldUp);
    mCamera->SetPos(oldEye, mTarget, mUp);
    mCamera->mParams->mMaxFov = mSavedMaxFov;
    mCamera->mParams->mMinFov = mSavedMinFov;
    mCamera->mParams->field_0x6c = mSavedParam_0x6c;
    mCamera->mParams->field_0x68 = mSavedParam_0x68;
    mCamera->SetCenterNew(false);
    mCamera->ResetPos(3.4e38f);
    mCamera->SetCenterNew(true);
    EVec3 newEye, newTarget, newUp;
    mCamera->GetPos(newEye, newTarget, newUp);
    mCamera->SetPosAndReset(eye, newTarget, newUp);
    mCamera->Update();
    StartOver(this);
    mState = 7;
    mCamera->SetPos(eye, target, up);
    SetFOV(fov);
    mCamera->Update();
    *(EMat4 *)field_0x80 = *(EMat4 *)field_0x0;
    field_0x288 = mFov;
}

int CameraDirector::AnimEventHandler(const AnimRef *, const EAnimNote &note, int)
{
    switch (note.mType) {
    case 13:
        if (mCamera && _globals.mPlayerPerson)
            HandleBloomEvent(note, _globals.mCameraDirector->GetFrameEffectsManager());
        break;
    case 14:
        if (mCamera && _globals.mPlayerPerson)
            HandleMotionBlurEvent(note, _globals.mCameraDirector->GetFrameEffectsManager());
        break;
    case 15:
        if (mCamera && _globals.mPlayerPerson)
            HandleDepthOfFieldEvent(note, _globals.mCameraDirector->GetFrameEffectsManager());
        break;
    case 5:
        Globs::pSound->PlayBySource(note.mName.c_str(), 0, -400, 0);
        break;
    case 6:
        switch (AtoI(note.mName.c_str())) {
        case 0x65:
        case 0x66:
        case 0x67:
            _globals.mTransitionLot = -1;
            break;
        case 0x68:
        case 0x69:
            LoadingScreenStateMachine::StartingLoad((CLoadingScreen::eLoadingScreenMode)3);
            break;
        }
        break;
    }
    return 0;
}

// Runs the events of an animation from one point for some ticks, all that follow when ticks is
// below 0. Returns where it stopped: an event that asks for it stops the time there.
int CameraDirector::ProcessAnimEvents(const AnimRef *anim, int from, int ticks)
{
    int count = 0;
    ERAnim *resource = (ERAnim *)_animman.GetRef(*(u32 *)anim);
    TArray<EAnimNote, TArrayERAnimAllocator> notes;
    if (resource) {
        count = resource->mNotes.GetCount();
        notes = resource->mNotes;
    }
    int end = from + ticks;
    int stop = end;
    for (int i = 0; i < count; i++) {
        if ((int)notes[i].field_0x0 >= from && (ticks < 0 || (int)notes[i].field_0x0 < end)) {
            if (AnimEventHandler(anim, notes[i], i)) {
                if ((int)notes[i].field_0x0 < stop)
                    stop = notes[i].field_0x0;
            }
        }
    }
    return stop;
}
