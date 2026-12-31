#include "base/core/EQuat.h"
#include "engine/core/EClockMan.h"
#include "game/CameraDirector.h"
#include "game/ESimsCamMath.h"
#include "game/interactor/CameraManager.h"

// Wii: GetFov, a function there.
static inline f32 GetFovInline(ESimsCam *camera)
{
    f32 ratio = camera->GetCurZoomRatio();
    return camera->mParams->mMaxFov * ratio + camera->mParams->mMinFov * (1.0f - ratio);
}

// Wii: Mag__5EQuatCFv, inlined on PS2.
static inline f32 Mag(const EQuat &q)
{
    return fastsqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
}

// Wii: __mi__5EQuatCFRC5EQuat and __mi__5EVec4CFv.
static inline EQuat operator-(const EQuat &a, const EQuat &b)
{
    return EQuat(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w);
}
static inline EVec4 operator-(const EVec4 &v)
{
    return EVec4(-v.x, -v.y, -v.z, -v.w);
}

// Wii: __as__5EVec4FRC5EVec3, which leaves w alone.
static inline void SetPoint(EVec4 &to, const EVec3 &from)
{
    to.x = from.x;
    to.y = from.y;
    to.z = from.z;
}

// The director's view as a value: returned by an inline, its address is made again for each use
// (SetUpInterpCamera). Name ours.
static inline EMat4 Copy(const EMat4 &m)
{
    return m;
}

// Remembers where the player's camera is, and works out how long the way from there to the
// director's own takes: a speed in type 0, a time in the other.
void CameraDirector::SetUpInterpCamera(f32 time, CamDirInterpType type)
{
    EVec3 eye, target, up;
    mCamera->GetPos(eye, target, up);
    ((EMat4 *)pad_0x40)->LookAtPos(eye, target, up);
    ((EMat4 *)pad_0x40)->Normalize();
    mInterpFov = ANGLE_DTOR(GetFovInline(mCamera));
    f32 fov = field_0x288;
    if (type == kCamDirInterp0) {
        EMat4 mat = Copy(*(EMat4 *)field_0x80);
        EQuat from, to;
        from.FromMat4(*(EMat4 *)pad_0x40);
        to.FromMat4(mat);
        f32 turn = Mag(from - to);
        EVec3 fromPos, toPos;
        fromPos = (*(EMat4 *)pad_0x40)[3];
        toPos = mat[3];
        f32 move = Mag(fromPos - toPos);
        mInterpTime = (turn >? move) * (1.0f / time);
        mInterpTime = CallFabsf(mInterpFov - fov) * (1.0f / time) >? mInterpTime;
    } else {
        mInterpTime = time;
    }
    mInterpStart = _pClockMan->GetSec(&_sysclock);
    field_0x2c0 = 1;
}

// One step of the way. False once it is there. Both views are followed down to one height, and it
// is the points they meet there that are blended, so that the picture's middle goes straight.
bool CameraDirector::Interp()
{
    bool moving = false;
    f32 part = (_pClockMan->GetSec(&_sysclock) - mInterpStart) / mInterpTime;
    if (!mCamera)
        return false;
    EMat4 to;
    to[0] = (*(EMat4 *)field_0x80)[0];
    to[1] = (*(EMat4 *)field_0x80)[1];
    to[2] = (*(EMat4 *)field_0x80)[2];
    to[3] = (*(EMat4 *)field_0x80)[3];
    to.Normalize();
    EMat4 mat;
    if (part < 1.0f && (EMat4 *)pad_0x40 != &to) {
        EVec3 fromPos((*(EMat4 *)pad_0x40)[3]);
        EVec3 fromDir(-(*(EMat4 *)pad_0x40)[2]);
        f32 fromLength;
        if (CallFabsf(fromDir[2]) > 0.001f)
            fromLength = (mGroundZ - fromPos[2]) / fromDir[2];
        else
            fromLength = 1.0f;
        EVec3 fromPoint = fromPos + fromLength * fromDir;
        EVec3 toPos(to[3]);
        EVec3 toDir(-to[2]);
        f32 toLength;
        if (CallFabsf(toDir[2]) > 0.001f)
            toLength = (mGroundZ - toPos[2]) / toDir[2];
        else
            toLength = 1.0f;
        EVec3 toPoint = toPos + toLength * toDir;
        EVec3 point = fromPoint + (toPoint - fromPoint) * part;
        mat.BlendQuat(part, *(EMat4 *)pad_0x40, to);
        EVec3 dir(-mat[2]);
        EVec3 pos = point - (fromLength + (toLength - fromLength) * part) * dir;
        SetPoint(mat[3], pos);
        moving = true;
    } else {
        mat = to;
    }
    f32 fov;
    if (part < 1.0f && mInterpFov != field_0x288) {
        moving = true;
        fov = mInterpFov + (field_0x288 - mInterpFov) * part;
    } else {
        fov = field_0x288;
    }
    EVec3 eye, target, up;
    mat.GetLookAtPos(eye, target, up);
    mCamera->SetPos(eye, target, up);
    SetFOV(fov);
    return moving;
}

// Radians. Widens the range of the Sims camera where it has to.
void CameraDirector::SetFOV(f32 radians)
{
    f32 fov = ANGLE_RTOD(radians);
    if (fov > mCamera->mParams->mMaxFov)
        mCamera->mParams->mMaxFov = fov;
    if (fov < mCamera->mParams->mMinFov)
        mCamera->mParams->mMinFov = fov;
    ESimsCam *camera = mCamera;
    f32 zoom = camera->mParams->GetMaxZoom() - camera->mParams->GetMinZoom();
    f32 range = camera->mParams->mMaxFov - camera->mParams->mMinFov;
    camera->mZoom = ((fov - camera->mParams->mMinFov) * zoom + camera->mParams->GetMinZoom() * range) / range;
}
