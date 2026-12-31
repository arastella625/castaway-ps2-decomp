#include "base/core/EQuat.h"
#include "common/EVecMath.h"

extern "C" {
f32 sinf(f32 x);
f32 cosf(f32 x);
f32 acosf(f32 x);
}

void EQuat::ToMat4(EMat4 &out) const
{
    f32 x2 = x + x;
    f32 y2 = y + y;
    f32 z2 = z + z;
    f32 wx = x2 * w;
    f32 wy = y2 * w;
    f32 wz = z2 * w;
    f32 xx = x2 * x;
    f32 xy = y2 * x;
    f32 xz = z2 * x;
    f32 yy = y2 * y;
    f32 yz = z2 * y;
    f32 zz = z2 * z;
    out.m[0][0] = 1.0f - (yy + zz);
    out.m[0][1] = xy + wz;
    out.m[0][2] = xz - wy;
    out.m[0][3] = 0.0f;
    out.m[1][0] = xy - wz;
    out.m[1][1] = 1.0f - (xx + zz);
    out.m[1][2] = yz + wx;
    out.m[1][3] = 0.0f;
    out.m[2][0] = xz + wy;
    out.m[2][1] = yz - wx;
    out.m[2][2] = 1.0f - (xx + yy);
    out.m[2][3] = 0.0f;
    out.m[3][0] = 0.0f;
    out.m[3][1] = 0.0f;
    out.m[3][2] = 0.0f;
    out.m[3][3] = 1.0f;
}

// Three rotations in radians, joined.
EQuat &EQuat::SetEuler(f32 a, f32 b, f32 c)
{
    f32 sa = sinf(a * 0.5f);
    f32 ca = cosf(a * 0.5f);
    f32 sb = sinf(b * 0.5f);
    f32 cb = cosf(b * 0.5f);
    f32 sc = sinf(c * 0.5f);
    f32 cc = cosf(c * 0.5f);
    f32 saCb = sa * cb;
    f32 caSb = ca * sb;
    f32 caCb = ca * cb;
    f32 saSb = sa * sb;
    x = saCb * cc - caSb * sc;
    y = caSb * cc + saCb * sc;
    z = caCb * sc - saSb * cc;
    w = caCb * cc + saSb * sc;
    return *this;
}

// A fraction of a rotation, by interpolating from none. (The name list calls this Set(f, f, f).)
EQuat &EQuat::Scale(f32 amount, const EQuat &q)
{
    if (amount == 0.0f) {
        x = y = z = 0.0f;
        w = 1.0f;
    } else if (amount == 1.0f) {
        *this = q;
    } else {
        EQuat none;
        none.x = none.y = none.z = 0.0f;
        none.w = 1.0f;
        // The first result is thrown away: Slerp overwrites all of it.
        Interpolate(amount, none, q);
        Slerp(amount, none, q);
    }
    return *this;
}

// The axis must be a unit vector.
EQuat &EQuat::Set(const EVec3 &axis, f32 angle)
{
    angle *= 0.5f;
    f32 s = sinf(angle);
    f32 c = cosf(angle);
    x = axis.x * s;
    y = axis.y * s;
    z = axis.z * s;
    w = c;
    return *this;
}

EQuat &EQuat::IdOutOfLine()
{
    x = y = z = 0.0f;
    w = 1.0f;
    return *this;
}

EQuat operator*(f32 s, const EQuat &q)
{
    return EQuat(s * q.x, s * q.y, s * q.z, s * q.w);
}

#ifdef NON_MATCHING
// All 132 words match. Parked for s_iNext, a function-local static, which the rebuild can't place.
// The game has the addresses of y and z ready before it needs them, as the arguments of an inline
// function would be. Name ours.
static inline void QuatFromMat4(const EMat4 &mat, f32 &x, f32 &y, f32 &z, f32 &w)
{
    static int s_iNext[3] = {1, 2, 0}; // 0x49FD18
    f32 trace = mat.m[0][0] + mat.m[1][1] + mat.m[2][2];
    if (trace > 0.0f) {
        f32 root = fastsqrtf(trace + 1.0f);
        w = root * 0.5f;
        root = 0.5f / root;
        x = (mat.m[1][2] - mat.m[2][1]) * root;
        y = (mat.m[2][0] - mat.m[0][2]) * root;
        z = (mat.m[0][1] - mat.m[1][0]) * root;
    } else {
        int i = 0;
        if (mat.m[1][1] > mat.m[0][0])
            i = 1;
        if (mat.m[2][2] > mat.m[i][i])
            i = 2;
        int j = s_iNext[i];
        int k = s_iNext[j];
        f32 root = fastsqrtf(mat.m[i][i] - mat.m[j][j] - mat.m[k][k] + 1.0f);
        f32 *out[3] = {&x, &y, &z};
        *out[i] = root * 0.5f;
        root = 0.5f / root;
        w = (mat.m[j][k] - mat.m[k][j]) * root;
        *out[j] = (mat.m[i][j] + mat.m[j][i]) * root;
        *out[k] = (mat.m[i][k] + mat.m[k][i]) * root;
    }
}

// The matrix must hold only a rotation.
void EQuat::FromMat4(const EMat4 &mat)
{
    QuatFromMat4(mat, x, y, z, w);
}
#endif

// How far the rotation turns about an axis, in radians.
f32 EQuat::ExtractAxisRotation(const EVec3 &about) const
{
    f32 mag = x * x + y * y + z * z;
    EVec3 axis;
    f32 angle;
    if (mag < 5e-07f) {
        angle = 0.0f;
        axis.Set(1.0f, 0.0f, 0.0f);
    } else {
        angle = 2.0f * acosf(w);
        mag = fastsqrtf(mag);
        f32 scale = 1.0f / mag;
        axis.Set(x * scale, y * scale, z * scale);
    }
    return ::Dot(axis, about) * angle;
}

// The short way round. b is by value because it may be negated.
EQuat &EQuat::Slerp(f32 t, const EQuat &a, EQuat b)
{
    f32 dot = a.Dot(b);
    if (dot < 0.0f) {
        b.Negate();
        dot = -dot;
    }
    if (t == 0.0f) {
        *this = a;
    } else if (t == 1.0f) {
        *this = b;
    } else if (dot >= 0.999f) {
        Lerp(t, a, b);
    } else {
        f32 angle = acosf(dot);
        f32 scale = 1.0f / sinf(angle);
        *this = Times(sinf((1.0f - t) * angle) * scale, a) + Times(sinf(t * angle) * scale, b);
    }
    return *this;
}

// Slerp without the choice of the short way round.
EQuat &EQuat::Interpolate(f32 t, const EQuat &a, const EQuat &b)
{
    if (t == 0.0f) {
        *this = a;
    } else if (t == 1.0f) {
        *this = b;
    } else {
        f32 dot = a.Dot(b);
        if (dot >= 0.999f) {
            Lerp(t, a, b);
        } else {
            f32 angle = acosf(dot);
            f32 scale = 1.0f / sinf(angle);
            *this = Times(sinf((1.0f - t) * angle) * scale, a) + Times(sinf(t * angle) * scale, b);
        }
    }
    return *this;
}
