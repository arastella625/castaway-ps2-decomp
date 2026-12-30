#include "game/interactor/CameraManager.h"

// The target, zoom, angle and tilt, which the camera keeps twice: the ones aimed at from 0x6fc and
// the ones in use from 0x71c. Name ours.
struct CameraAim {
    EVec3 mTarget;
    f32 mZoom;
    f32 mRotAng;
    f32 mTilt;
};

inline void ESimsCam::SnapActualCameraParamsToTarget()
{
    *(CameraAim *)pad_0x71c = *(CameraAim *)&mTarget;
}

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
