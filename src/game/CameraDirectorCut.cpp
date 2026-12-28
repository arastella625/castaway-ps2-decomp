#include "common/EVec3.h"
#include "common/EVec4.h"
#include "game/CameraDirector.h"
#include "game/GameData.h"
#include "game/animation/SAnimator2.h"
#include "game/interactor/CameraManager.h"
#include "game/simulator/core/Lot.h"

extern u32 _framecount; // 0x49FDB8

EVec4 operator*(const EVec4 &v, const EMat4 &mat); // 0x342F68

// Wii: a function of its own.
inline EVec4 &operator*=(EVec4 &v, const EMat4 &mat)
{
    v = v * mat;
    return v;
}

// Wii: FlipXCoord, in an unnamed namespace. Mirrors a point across the plane `to` sets up.
static inline void FlipXCoord(EVec4 &v, const EMat4 &to, const EMat4 &back)
{
    v *= to;
    v.x = -v.x;
    v *= back;
}

// Wii: ANGLE_DTOR, on constants only. A camera animation keeps its field of view in the scale
// of the first node; one outside 15 to 80 degrees is taken for 45.
#define DEGREES(angle) ((angle) * 0.0174532942f)

static inline f32 FieldOfView(const EACNodeState *states)
{
    return ((const f32 *)states)[0x38 / 4];
}

// Wii: EAnimController::SetGlobalSpeed, inlined on PS2.
static inline void SetGlobalSpeed(EAnimController &animator, f32 speed)
{
    *(f32 *)&animator.pad_0x50[3] = speed;
}

// Wii: two more of its functions, inlined on PS2.
static inline EACNodeState *GetNodeStates(EAnimController &animator) { return animator.mNodeStates; }

static inline int NodeCount(const EAnimController::NodeInfo *info)
{
    return info ? info->GetSize() : 0;
}

// Wii's name. Plays a camera animation from its first frame and puts the camera where it starts.
void CameraDirector::SetCameraCutAnim(int anim)
{
    if (!mCamera)
        return;
    if (mMode == 2)
        return;
    if (!IsEnabled())
        return;
    if (!NodeCount(mAnimator.mNodeInfo))
        return;
    mAnimator.StopAllTracks();
    mAnim = 0;
    if (!mAnimator.SetTrackAnim((eTrackFlags)1, anim, -1, -1.0f, 0))
        return;

    EMat4 &mat = *(EMat4 *)field_0x80;
    mat.Id();
    if (mDummyMat)
        mat = *mDummyMat;
    if (mOffsetMat) {
        EMat4 product;
        product.Mult4x4(mat, *mOffsetMat);
        mat = product;
    }
    *(EMat4 *)field_0x140 = mat;
    ((EMat4 *)field_0x100)->Invert(*(EMat4 *)field_0x140);
    mAnimator.Update(0, 0, EVec3(1.0f));
    mAnimator.Compute(mat, _framecount);
    EMat4 *node = mAnimator.GetNodeMatrices();
    if (!node)
        return;
    mat = *node;

    EVec3 eye;
    EVec3 target;
    EVec3 up;
    mCamera->GetPos(eye, target, up);
    EACNodeState *states = GetNodeStates(mAnimator);
    if (states) {
        field_0x288 = FieldOfView(states);
        if (field_0x288 < DEGREES(15.0f) || field_0x288 > DEGREES(80.0f))
            field_0x288 = DEGREES(45.0f);
    }
    field_0x294 = mAnimator.GetTrackFrame((eTrackFlags)0x20000);
    mState = 3;
    field_0x2c8 = 1;
    DisableControls();
}

// Wii's name. Moves the camera to where its animation has got to, mirrored for a mirrored one.
void CameraDirector::UpdateCameraPosAndFOV()
{
    if (mCamera) {
        if (_gd.mDrawGameStates)
            SetGlobalSpeed(mAnimator, gSimulator->GetSpeedMultiplier());
        else
            SetGlobalSpeed(mAnimator, 1.0f);
        EMat4 mat(*(EMat4 *)field_0x80);
        mAnimator.Update(0, 0, EVec3(1.0f));
        mAnimator.Compute(mat, _framecount);
        EMat4 *node = mAnimator.GetNodeMatrices();
        if (node) {
            EVec3 eye;
            EVec3 target;
            EVec3 up;
            node->GetLookAtPos(eye, target, up);
            if (field_0x2b8) {
                EVec4 eye4(eye);
                EVec4 target4(target);
                EVec4 up4(up);
                up4.w = 0.0f;
                FlipXCoord(eye4, *(EMat4 *)field_0x100, *(EMat4 *)field_0x140);
                FlipXCoord(target4, *(EMat4 *)field_0x100, *(EMat4 *)field_0x140);
                FlipXCoord(up4, *(EMat4 *)field_0x100, *(EMat4 *)field_0x140);
                eye = eye4;
                target = target4;
                up = up4;
            }
            mCamera->SetPos(eye, target, up);
        }
        EACNodeState *states = GetNodeStates(mAnimator);
        if (states) {
            f32 fov = FieldOfView(states);
            if (fov < DEGREES(15.0f) || fov > DEGREES(80.0f))
                fov = DEGREES(45.0f);
            SetFOV(fov);
        }
    } else {
        if (mAnimator.IsTrackValid((eTrackFlags)0x20000))
            mAnimator.StopAllTracks();
    }
}
