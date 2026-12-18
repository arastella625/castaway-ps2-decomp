#include "base/core/EQuat.h"

extern "C" {
f32 sinf(f32 x);
f32 cosf(f32 x);
}

#ifdef NON_MATCHING
// 3 of 67 words: the game multiplies zz by t before xx and yy, ours after them. Tried: the squares,
// products and sines in every order of three, the sums with c first or in the stores, and zz in
// its store.
// About a unit axis.
EMat4 &EMat4::Rotate(const EVec3 &axis, f32 angle)
{
    f32 s = sinf(angle);
    f32 c = cosf(angle);
    f32 t = 1.0f - c;
    f32 x = axis.x;
    f32 y = axis.y;
    f32 z = axis.z;
    f32 xx = x * x * t + c;
    f32 yy = y * y * t + c;
    f32 zz = z * z * t + c;
    f32 xy = x * y * t;
    f32 xz = x * z * t;
    f32 yz = y * z * t;
    f32 xs = x * s;
    f32 ys = y * s;
    f32 zs = z * s;
    m[0][0] = xx;
    m[0][1] = xy + zs;
    m[0][2] = xz - ys;
    m[0][3] = 0.0f;
    m[1][0] = xy - zs;
    m[1][1] = yy;
    m[1][2] = yz + xs;
    m[1][3] = 0.0f;
    m[2][0] = xz + ys;
    m[2][1] = yz - xs;
    m[2][2] = zz;
    m[2][3] = 0.0f;
    m[3][0] = 0.0f;
    m[3][1] = 0.0f;
    m[3][2] = 0.0f;
    m[3][3] = 1.0f;
    return *this;
}

#endif

EMat4 &EMat4::PostScale(const EVec3 &scale)
{
    m[0][0] *= scale.x;
    m[1][0] *= scale.x;
    m[2][0] *= scale.x;
    m[3][0] *= scale.x;
    m[0][1] *= scale.y;
    m[1][1] *= scale.y;
    m[2][1] *= scale.y;
    m[3][1] *= scale.y;
    m[0][2] *= scale.z;
    m[1][2] *= scale.z;
    m[2][2] *= scale.z;
    m[3][2] *= scale.z;
    return *this;
}

static inline EVec3 Sub(const EVec3 &a, const EVec3 &b)
{
    return EVec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

static inline EVec3 Mul(const EVec3 &a, f32 b)
{
    return EVec3(a.x * b, a.y * b, a.z * b);
}

static inline EVec3 Plus(const EVec3 &a, const EVec3 &b)
{
    return EVec3(a.x + b.x, a.y + b.y, a.z + b.z);
}

// The game copies both arguments once more than the calls need, as these would when inlined.
static inline void Blend(EQuat &out, f32 amount, const EQuat &a, EQuat b)
{
    out.Slerp(amount, a, b);
}

static inline void SetPosition(EMat4 &mat, EVec3 position)
{
    mat.m[3][0] = position.x;
    mat.m[3][1] = position.y;
    mat.m[3][2] = position.z;
}

// Rotation and position part of the way between two matrices; any scale is lost.
EMat4 &EMat4::BlendQuat(f32 amount, const EMat4 &from, const EMat4 &to)
{
    EQuat fromRotation;
    EQuat toRotation;
    fromRotation.FromMat4(from);
    toRotation.FromMat4(to);
    // Assigned, not initialized: the game copies the rows as words, as EVec3's implicit
    // operator= does, where its copy constructor would copy floats.
    EVec3 fromPosition;
    fromPosition = *(const EVec3 *)from.m[3];
    EVec3 toPosition;
    toPosition = *(const EVec3 *)to.m[3];
    EQuat rotation;
    Blend(rotation, amount, fromRotation, toRotation);
    rotation.ToMat4(*this);
    EVec3 position;
    EVec3 unused; // the frame has room for one more
    position = Plus(fromPosition, Mul(Sub(toPosition, fromPosition), amount));
    m[3][0] = position.x;
    m[3][1] = position.y;
    m[3][2] = position.z;
    return *this;
}

f32 EMat4::ExtractAxisRotation(const EVec3 &axis) const
{
    EQuat rotation;
    rotation.FromMat4(*this);
    return rotation.ExtractAxisRotation(axis);
}
