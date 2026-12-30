#include "base/core/EQuat.h"

extern "C" {
f32 sinf(f32 x);
f32 cosf(f32 x);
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
