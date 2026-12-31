#include "game/interactor/CameraManager.h"
#include "common/EVec3Length.h"

// Puts the camera behind the target on the eye's side, at the lowest tilt and the default zoom. The
// angle is measured from the one between the parameters' two points.
void ESimsCam::SetPosAndReset(const EVec3 &eye, const EVec3 &target, const EVec3 &up)
{
    mEye = eye;
    f32 angle = CalcZAxisTheta(target - eye) - CalcZAxisTheta(mParams->mStartTarget - mParams->field_0xac);
    if (angle < 0.0f)
        angle += 6.2831855f;
    mTilt = mParams->GetMinTilt();
    mRotAng = angle * 57.295776f;
    mZoom = mParams->mStartZoom;
    mTarget = target;
    mUp = up;
    field_0x764 = 0.0f;
    SnapActualCameraParamsToTarget();
    SetWinPos(*GetWin());
}

// Puts the camera at `eye`, looking at `target`, with the zoom, tilt and angle that give that.
void ESimsCam::SetPos(const EVec3 &eye, const EVec3 &target, const EVec3 &up)
{
    mEye = eye;
    EVec3 direction = target - eye;
    f32 pitch = CalcPitch(direction);
    f32 angle = CalcZAxisTheta(direction);
    angle -= CalcZAxisTheta(mParams->mStartTarget - mParams->field_0xac);
    if (angle < 0.0f)
        angle += 6.2831855f;
    mTilt = pitch * 57.295776f;
    mRotAng = angle * 57.295776f;
    mZoom = Mag(direction);
    mTarget = target;
    mUp = up;
    SnapActualCameraParamsToTarget();
    SetWinPos(*GetWin());
}

// The same body, as on the Wii.
void ESimsCam::ForcePosition(const EVec3 &eye, const EVec3 &target, const EVec3 &up)
{
    mEye = eye;
    EVec3 direction = target - eye;
    f32 pitch = CalcPitch(direction);
    f32 angle = CalcZAxisTheta(direction);
    angle -= CalcZAxisTheta(mParams->mStartTarget - mParams->field_0xac);
    if (angle < 0.0f)
        angle += 6.2831855f;
    mTilt = pitch * 57.295776f;
    mRotAng = angle * 57.295776f;
    mZoom = Mag(direction);
    mTarget = target;
    mUp = up;
    SnapActualCameraParamsToTarget();
    SetWinPos(*GetWin());
}
