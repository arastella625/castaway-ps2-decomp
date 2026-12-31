#include "game/interactor/CameraManager.h"
#include "game/ESimsCamMath.h"

void ESimsCam::CalcEyePositionRayInteractorMode(EVec3 &eye, CameraParameters &params)
{
    EMat4 mat;
    mat.Id();
    f32 z = eye.z;
    EVec3 offset = mParams->mStartTarget - mParams->field_0xac;
    EVec3 back = -offset;
    back[2] = 0.0f;
    EVec3 axis(NormalizeFlatNew(EVec3(back.y, -back.x, 0.0f)));
    mat.Rotate(axis, ANGLE_DTOR(params.mTilt));
    mat.PostRotateZ(ANGLE_DTOR(params.mRotAng));
    back = mat * back;
    EVec3 pos(back);
    EVec3 dir(pos);
    Normalize(dir);
    pos = params.mTarget + dir * params.mZoom;
    bool adjusted = false;
    bool legal = true;
    if (IsManipulatorOnIllegalSpot())
        legal = false;
    if (mActual.mZoom >= mParams->GetMinZoom())
        adjusted = AdjustEyePositionForNoCameraZone(pos, params.mTarget, legal);
    else
        eye = pos;
    if (!adjusted) {
        if (legal) {
            InterpolateSmoothCameraHeight(pos, z, params);
            eye.z = pos.z;
        } else {
            InterpolateSmoothCameraHeight(eye, z, params);
        }
    }
    if (adjusted)
        UpdateCameraPositionForTerrainDetection(params);
}

void ESimsCam::CalcEyePositionBluePrintMode(EVec3 &eye, const CameraParameters &params)
{
    EMat4 mat;
    mat.Id();
    EVec3 offset = mParams->mStartTarget - mParams->field_0xac;
    EVec3 back = -offset;
    back[2] = 0.0f;
    EVec3 axis(NormalizeFlatNew(EVec3(back.y, -back.x, 0.0f)));
    mat.Rotate(axis, ANGLE_DTOR(params.mTilt));
    mat.PostRotateZ(ANGLE_DTOR(params.mRotAng));
    back = mat * back;
    eye = back;
    if (params.mTilt >= 89.98f) {
        EMat4 turn;
        turn.Id();
        turn.RotateZ(ANGLE_DTOR(params.mRotAng));
        // The Wii's turn * EVec3(1, 0, 0), written out: PS2 has none of the products with 0.
        EVec3 up(1.0f, 0.0f, 0.0f);
        mUp = EVec3(turn.m[0][0] + turn.m[3][0], turn.m[0][1] + turn.m[3][1], turn.m[0][2] + turn.m[3][2]);
    }
    EVec3 dir(eye);
    Normalize(dir);
    eye = params.mTarget + dir * params.mZoom;
}

void ESimsCam::CalcEyePosition(EVec3 &eye, const CameraParameters &params) const
{
    EMat4 mat;
    mat.Id();
    EVec3 offset = mParams->mStartTarget - mParams->field_0xac;
    EVec3 back = -offset;
    back[2] = 0.0f;
    EVec3 axis(NormalizeFlatNew(EVec3(back.y, -back.x, 0.0f)));
    mat.Rotate(axis, ANGLE_DTOR(params.mTilt));
    mat.PostRotateZ(ANGLE_DTOR(params.mRotAng));
    back = mat * back;
    back += mParams->field_0xac + offset;
    eye = back;
    EVec3 dir(NormalizeNew((eye - mParams->mStartTarget)));
    eye = params.mTarget + dir * params.mZoom;
}

void ESimsCam::CalcAndAdjustEyePosition(EVec3 &eye, CameraParameters &params)
{
    EMat4 mat;
    mat.Id();
    f32 z = eye.z;
    EVec3 offset = mParams->mStartTarget - mParams->field_0xac;
    EVec3 back = -offset;
    back[2] = 0.0f;
    EVec3 axis(NormalizeFlatNew(EVec3(back.y, -back.x, 0.0f)));
    mat.Rotate(axis, ANGLE_DTOR(params.mTilt));
    mat.PostRotateZ(ANGLE_DTOR(params.mRotAng));
    back = mat * back;
    EVec3 pos(back);
    EVec3 dir(pos);
    Normalize(dir);
    pos = params.mTarget + dir * params.mZoom;
    bool adjusted = false;
    if (mActual.mZoom >= mParams->GetMinZoom())
        adjusted = AdjustEyePositionForNoCameraZone(pos, params.mTarget, true);
    else
        eye = pos;
    if (!adjusted) {
        InterpolateSmoothCameraHeight(pos, z, params);
        eye.z = pos.z;
    }
    UpdateCameraPositionForTerrainDetection(params);
}
