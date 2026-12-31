#include "base/core/EQuat.h"
#include "common/EGlobal.h"
#include "common/EVec3Length.h"
#include "common/EVec4.h"
#include "game/animation/AnimProps.h"
#include "game/animation/SAnimator2.h"

// Wii: IKData, which bends an arm or a leg so that its end reaches a point, with the boar's and the
// chimp's own.

extern "C" f32 asinf(f32 x);
extern "C" f32 atanf(f32 x);
extern "C" f32 sinf(f32 x);
extern "C" f32 cosf(f32 x);
void Transform(EVec4 &result, const EMat4 &matrix, const EVec4 &v); // 0x3DB168

static const f32 kPi = 3.14159265f;

static inline EVec4 operator-(const EVec4 &a, const EVec4 &b)
{
    return EVec4(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w);
}

// The product as a constructor: the game keeps the temporary's address for all of ComputeIK.
struct TransformedVec4 : public EVec4 {
    TransformedVec4(const EVec4 &v, const EMat4 &mat) { Transform(*this, mat, v); }
};

static inline EVec4 operator*(const EVec4 &v, const EMat4 &mat)
{
    return TransformedVec4(v, mat);
}

// Wii: __ml__5EMat4CFRC5EMat4. GCC's named return value; without it the result is copied.
static inline EMat4 operator*(const EMat4 &a, const EMat4 &b) return result;
{
    result.Mult4x4(a, b);
}

// The same for a copy (the boar's and the chimp's ComputeIKBoneOrient).
static inline EMat4 Copy(const EMat4 &mat) return result(mat);
{
}

IKData::IKData()
    : mRestAngle(0.0f), mTargetAngle(0.0f), mRestHinge(0.0f), mComputed(0), field_0x2ac(0), mEnabled(0),
      field_0x2b4(0), mIsArm(0), mIsLeft(0)
{
    mTarget.Id();
    mBoneIndices[kRoot] = 0;
    mBoneIndices[kHinge] = 0;
    mBoneIndices[kEnd] = 0;
}

void IKData::ComputeBoneInfo(EAnimController *controller)
{
    if (mComputed)
        return;
    EMat4 root;
    EMat4 hinge;
    EMat4 end;
    controller->CalcNodeBindPose(mBoneIndices[kRoot], root);
    controller->CalcNodeBindPose(mBoneIndices[kHinge], hinge);
    controller->CalcNodeBindPose(mBoneIndices[kEnd], end);
    EVec3 upper(root[3] - hinge[3]);
    EVec3 lower(hinge[3] - end[3]);
    EVec3 whole(root[3] - end[3]);
    mUpperLength = Mag(upper);
    mLowerLength = Mag(lower);
    controller->CalcNodeBindPose(mBoneIndices[kRoot], mBindPoses[kRoot]);
    controller->CalcNodeBindPoseInv(mBoneIndices[kRoot], mBindPosesInv[kRoot]);
    controller->CalcNodeBindPose(mBoneIndices[kHinge], mBindPoses[kHinge]);
    controller->CalcNodeBindPoseInv(mBoneIndices[kHinge], mBindPosesInv[kHinge]);
    controller->CalcNodeBindPose(mBoneIndices[kEnd], mBindPoses[kEnd]);
    controller->CalcNodeBindPoseInv(mBoneIndices[kEnd], mBindPosesInv[kEnd]);
    mRestAngle = kPi - acosf((upper.MagSq() + lower.MagSq() - whole.MagSq()) / (2.0f * mUpperLength * mLowerLength));
    mRestHinge = hinge[3] * mBindPosesInv[kRoot];
    mComputed = 1;
}

inline void IKData::ComputeParentOrient(EAnimController *controller, EMat4 &orient, EMat4 &inverse)
{
    controller->CalcNodeOrient(controller->GetNodeParentIdx(mBoneIndices[kRoot]), orient);
    inverse.Invert(orient);
}

// Turns the matrix and leaves its position alone.
void IKData::PreRotateMatrixWithQuatNoTrans(EMat4 &mat, EQuat &rotation)
{
    EVec4 translation(mat[3]);
    mat[3] = EVec4(0.0f, 0.0f, 0.0f, 1.0f);
    EMat4 turn;
    rotation.ToMat4(turn);
    EMat4 result = turn * mat;
    mat = result;
    mat[3] = translation;
}

inline void IKData::UpdateBoneInAnimController(EAnimController *controller, u32 node, EMat4 &orient,
    EMat4 &bindPoseInv)
{
    EMat4 &mat = *controller->GetNodeMatrix(node);
    EMat4 result = bindPoseInv * orient;
    mat = result;
    if (controller->mModelScale != 1.0f)
        mat.PreScale(controller->mModelScale);
}

void IKData::ComputeIKBoneOrient(EAnimController *controller, EQuat &rootTurn, EQuat &hingeTurn)
{
    EMat4 parent;
    EMat4 parentInv;
    ComputeParentOrient(controller, parent, parentInv);
    EMat4 local = mBones[kRoot] * parentInv;
    PreRotateMatrixWithQuatNoTrans(local, rootTurn);
    EMat4 root = local * parent;
    UpdateBoneInAnimController(controller, mBoneIndices[kRoot], root, mBindPosesInv[kRoot]);
    EMat4 hingeLocal = mBindPoses[kHinge] * mBindPosesInv[kRoot];
    PreRotateMatrixWithQuatNoTrans(hingeLocal, hingeTurn);
    EMat4 hinge = hingeLocal * root;
    UpdateBoneInAnimController(controller, mBoneIndices[kHinge], hinge, mBindPosesInv[kHinge]);
    EMat4 hingeInv;
    hingeInv.Invert(mBones[kHinge]);
    EMat4 endLocal = mBones[kEnd] * hingeInv;
    EMat4 end = endLocal * hinge;
    UpdateBoneInAnimController(controller, mBoneIndices[kEnd], end, mBindPosesInv[kEnd]);
    EMat4 endInv;
    endInv.Invert(mBones[kEnd]);
    UpdateChildBones(controller, mBoneIndices[kEnd], end, endInv, mBindPosesInv[kEnd]);
}

// Everything past the end moves with it.
void IKData::UpdateChildBones(EAnimController *controller, u32 node, EMat4 &orient, EMat4 &orientInv,
    EMat4 &bindPoseInv)
{
    u32 count = controller->GetNodeChildrenSize(node);
    for (u32 i = 0; i < count; i++) {
        u32 child = controller->GetNodeChildNodeIdx(node, i);
        EMat4 old;
        controller->CalcNodeOrient(child, old);
        EMat4 local = old * orientInv;
        EMat4 moved = local * orient;
        EMat4 childInv;
        controller->CalcNodeBindPoseInv(child, childInv);
        UpdateBoneInAnimController(controller, child, moved, childInv);
        EMat4 oldInv;
        oldInv.Invert(old);
        UpdateChildBones(controller, child, moved, oldInv, childInv);
    }
}

#ifdef NON_MATCHING
// 5 instructions of 475: the game keeps the address that the inverse's copy and hingeAxis share in
// s0, and we work it out each time. Tried: the copy as a temporary, a parameter by value, a named
// return value, a pointer, a derived class, through a second inline, and in a block of ComputeIK
// itself (s0 is right then, but toRoot's address gets a register too); hingeAxis as a reference,
// and the two turns by Set, by assignment and by an inline that returns them.
#define UNIT_CLAMP(x) (-1.0f <= (x) ? (x) <? 1.0f : -1.0f)

static inline EVec3 Cross(const EVec3 &a, const EVec3 &b)
{
    return EVec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

static inline f32 Dot(const EVec3 &a, const EVec3 &b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// Wii: VectorRotate__5EMat4CFRC5EVec3.
static inline EVec3 VectorRotate(const EMat4 &mat, const EVec3 &v)
{
    EVec3 result;
    result.x = v.x * mat.m[0][0] + v.y * mat.m[1][0] + v.z * mat.m[2][0];
    result.y = v.x * mat.m[0][1] + v.y * mat.m[1][1] + v.z * mat.m[2][1];
    result.z = v.x * mat.m[0][2] + v.y * mat.m[1][2] + v.z * mat.m[2][2];
    return result;
}

// Wii: Invert__5EMat4Fv.
static inline EMat4 &Invert(EMat4 &mat)
{
    EMat4 copy(mat);
    return mat.Invert(copy);
}

// The law of cosines gives the hinge's bend, and the law of sines the root's lift off the line to the
// target. The two turns at the end take the hinge there.
void IKData::ComputeIK(EAnimController *controller, EMat4 &mat)
{
    if (!_globals.mEnableIK)
        return;
    EVec3 reach(mBones[kRoot][3] - mTarget[3]);
    if (Mag(reach) > mUpperLength + mLowerLength)
        return;
    EVec3 change(mBones[kEnd][3] - mTarget[3]);
    if (change.MagSq() < 0.00001f)
        return;
    EMat4 rootInv;
    rootInv.Invert(mBones[kRoot]);
    EVec3 target(mTarget[3] * rootInv);
    EVec3 hinge(mBones[kHinge][3] * rootInv);
    f32 upperSq = mUpperLength * mUpperLength;
    f32 lowerSq = mLowerLength * mLowerLength;
    f32 distance = Mag(target);
    f32 ratio = (upperSq + lowerSq - reach.MagSq()) / (2.0f * mUpperLength * mLowerLength);
    f32 angle = acosf(UNIT_CLAMP(ratio));
    f32 bend = kPi - angle;
    bend = mRestAngle - bend;
    f32 sine = mLowerLength * sinf(angle) / distance;
    f32 lift = asinf(UNIT_CLAMP(sine));
    EVec3 direction(target);
    Normalize(direction);
    EVec3 along = cosf(lift) * mUpperLength * direction;
    EVec3 current(hinge);
    Normalize(current);
    EVec3 side = current - Dot(current, direction) * direction;
    Normalize(side);
    EVec3 wanted = along + sinf(lift) * mUpperLength * side;
    EVec3 wantedDirection(wanted);
    Normalize(wantedDirection);
    f32 turn = acosf(Dot(wantedDirection, current));
    EVec3 axis = Cross(direction, side);
    Normalize(axis);
    EMat4 toRoot = mBindPoses[kHinge] * mBindPosesInv[kRoot];
    Invert(toRoot);
    EVec3 hingeAxis = VectorRotate(toRoot, axis);
    EQuat rootTurn(axis, turn);
    EQuat hingeTurn(hingeAxis, bend);
    ComputeIKBoneOrient(controller, rootTurn, hingeTurn);
}
#endif

// The same angles, but turns about two of the axes: the legs stay in one plane.
void IKDataBoar::ComputeIK(EAnimController *controller, EMat4 &mat)
{
    if (!_globals.mEnableIK)
        return;
    EVec3 reach(mBones[kRoot][3] - mTarget[3]);
    if (Mag(reach) > mUpperLength + mLowerLength)
        return;
    EVec3 change(mBones[kEnd][3] - mTarget[3]);
    if (change.MagSq() < 0.00001f)
        return;
    EMat4 rootInv;
    rootInv.Invert(mBones[kRoot]);
    EVec3 target(mTarget[3] * rootInv);
    f32 upperSq = mUpperLength * mUpperLength;
    f32 lowerSq = mLowerLength * mLowerLength;
    f32 distance = Mag(target);
    f32 angle = acosf((upperSq + lowerSq - reach.MagSq()) / (2.0f * mUpperLength * mLowerLength));
    f32 bend = kPi - angle;
    bend = mRestAngle - bend;
    f32 lift = asinf(mLowerLength * sinf(angle) / distance);
    f32 sign = mIsArm ? -1.0f : 1.0f;
    lift *= sign;
    bend *= sign;
    f32 pitch = asinf(target.y / distance);
    f32 yaw = atanf(target.x / -target.z);
    f32 rest = atanf(mRestHinge.y / -mRestHinge.z);
    f32 rootPitch = lift + pitch - rest;
    yaw = yaw - atanf(mRestHinge.x / -mRestHinge.z);
    EQuat rootTurn(rootPitch, yaw, 0.0f);
    EQuat hingeTurn(bend, 0.0f, 0.0f);
    ComputeIKBoneOrient(controller, rootTurn, hingeTurn);
}

void IKDataBoar::ComputeIKBoneOrient(EAnimController *controller, EQuat &rootTurn, EQuat &hingeTurn)
{
    EMat4 parent;
    EMat4 parentInv;
    ComputeParentOrient(controller, parent, parentInv);
    EMat4 local = mBones[kRoot] * parentInv;
    PreRotateMatrixWithQuatNoTrans(local, rootTurn);
    EMat4 root = local * parent;
    UpdateBoneInAnimController(controller, mBoneIndices[kRoot], root, mBindPosesInv[kRoot]);
    EMat4 hingeLocal = mBindPoses[kHinge] * mBindPosesInv[kRoot];
    PreRotateMatrixWithQuatNoTrans(hingeLocal, hingeTurn);
    EMat4 hinge = hingeLocal * root;
    UpdateBoneInAnimController(controller, mBoneIndices[kHinge], hinge, mBindPosesInv[kHinge]);
    EMat4 hingeInv;
    hingeInv.Invert(mBones[kHinge]);
    EMat4 end = Copy(mTarget);
    UpdateBoneInAnimController(controller, mBoneIndices[kEnd], end, mBindPosesInv[kEnd]);
    EMat4 endInv;
    endInv.Invert(mBones[kEnd]);
    UpdateChildBones(controller, mBoneIndices[kEnd], end, endInv, mBindPosesInv[kEnd]);
}

void IKDataChimp::ComputeIKBoneOrient(EAnimController *controller, EQuat &rootTurn, EQuat &hingeTurn)
{
    EMat4 parent;
    EMat4 parentInv;
    ComputeParentOrient(controller, parent, parentInv);
    EMat4 local = mBones[kRoot] * parentInv;
    PreRotateMatrixWithQuatNoTrans(local, rootTurn);
    EMat4 root = local * parent;
    UpdateBoneInAnimController(controller, mBoneIndices[kRoot], root, mBindPosesInv[kRoot]);
    EMat4 hingeLocal = mBindPoses[kHinge] * mBindPosesInv[kRoot];
    EMat4 rootInv;
    rootInv.Invert(mBones[kRoot]);
    EMat4 clip = mBones[kHinge] * rootInv;
    EVec3 clipAngles = clip.ToEulerXYZ();
    clipAngles *= 1.0f;
    EVec3 angles = hingeLocal.ToEulerXYZ();
    PreRotateMatrixWithQuatNoTrans(hingeLocal, hingeTurn);
    angles = hingeLocal.ToEulerXYZ();
    EMat4 hinge = hingeLocal * root;
    UpdateBoneInAnimController(controller, mBoneIndices[kHinge], hinge, mBindPosesInv[kHinge]);
    EMat4 hingeInv;
    hingeInv.Invert(mBones[kHinge]);
    EMat4 end = Copy(mTarget);
    UpdateBoneInAnimController(controller, mBoneIndices[kEnd], end, mBindPosesInv[kEnd]);
    EMat4 endInv;
    endInv.Invert(mBones[kEnd]);
    UpdateChildBones(controller, mBoneIndices[kEnd], end, endInv, mBindPosesInv[kEnd]);
}

void IKData::Init(u32 root, u32 hinge, u32 end)
{
    mBoneIndices[kRoot] = root;
    mBoneIndices[kHinge] = hinge;
    mBoneIndices[kEnd] = end;
}

int IKData::GetIKBoneIdx(eIKBoneIndices bone) const
{
    if (bone < kBoneCount)
        return mBoneIndices[bone];
    return 0;
}

void IKData::SetOriginalBonesPosOrient(EAnimController *controller)
{
    for (u32 i = 0; i < kBoneCount; i++)
        controller->CalcNodeOrient(mBoneIndices[i], mBones[i]);
    ComputeBoneInfo(controller);
}

void IKDataChimp::ComputeIK(EAnimController *controller, EMat4 &mat)
{
    IKData::ComputeIK(controller, mat);
}

void IKData::AdjustTargetHeight(EVec3 &target, f32 delta)
{
    target.z += delta;
}

void IKData::SetTargetAngle(f32 angle)
{
    mTargetAngle = angle;
}

// The boar has its own of these two, and ignores the angle.
void IKDataBoar::AdjustTargetHeight(EVec3 &target, f32 delta)
{
    target.z += delta;
}

void IKDataBoar::SetTargetAngle(f32 angle)
{
}
