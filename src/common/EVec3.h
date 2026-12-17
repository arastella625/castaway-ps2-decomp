#ifndef COMMON_EVEC3_H
#define COMMON_EVEC3_H

#include "common/types.h"

struct EVec3 {
    f32 x, y, z;

    EVec3() {}
    EVec3(f32 x_, f32 y_, f32 z_) : x(x_), y(y_), z(z_) {}
    // Wii: __ct__5EVec3Ff, all three components the same.
    explicit EVec3(f32 v) { x = y = z = v; }
    EVec3 &operator+=(const EVec3 &other)
    {
        x += other.x;
        y += other.y;
        z += other.z;
        return *this;
    }
    void Set(f32 v) { x = y = z = v; } // Wii: Set__5EVec3Ff
};

inline EVec3 operator+(const EVec3 &a, const EVec3 &b) { return EVec3(a.x + b.x, a.y + b.y, a.z + b.z); }
inline EVec3 operator-(const EVec3 &a, const EVec3 &b) { return EVec3(a.x - b.x, a.y - b.y, a.z - b.z); }
inline bool operator!=(const EVec3 &a, const EVec3 &b) { return !(a.x == b.x && a.y == b.y && a.z == b.z); }
inline EVec3 operator*(f32 s, const EVec3 &v) { return EVec3(s * v.x, s * v.y, s * v.z); }
// Wii: __ml__5EVec3CFf.
inline EVec3 operator*(const EVec3 &v, f32 s) { return EVec3(v.x * s, v.y * s, v.z * s); }

STATIC_ASSERT(EVec3_size, sizeof(EVec3) == 0xc);

// Rows of four. Only what routing and Snap use.
struct EMat4 {
    f32 m[4][4];

    void Id(); // 0x3DB680  Wii's name: the identity
    // Wii: Translate, Scale and PreScale. The Wii's take three floats.
    void Translate(const EVec3 &v);                   // 0x3DB6D0
    EMat4 &PreScale(const EVec3 &v);                  // 0x1757D0

    EVec3 operator*(const EVec3 &v) const
    {
        return EVec3(v.x * m[0][0] + v.y * m[1][0] + v.z * m[2][0] + m[3][0],
                     v.x * m[0][1] + v.y * m[1][1] + v.z * m[2][1] + m[3][1],
                     v.x * m[0][2] + v.y * m[1][2] + v.z * m[2][2] + m[3][2]);
    }
} __attribute__((aligned(16))); // copied in quadwords (CasSimRenderer::SetBaseOrient)

inline EVec3 operator*(const EVec3 &v, const EMat4 &mat)
{
    return EVec3(v.x * mat.m[0][0] + v.y * mat.m[1][0] + v.z * mat.m[2][0] + mat.m[3][0],
                 v.x * mat.m[0][1] + v.y * mat.m[1][1] + v.z * mat.m[2][1] + mat.m[3][1],
                 v.x * mat.m[0][2] + v.y * mat.m[1][2] + v.z * mat.m[2][2] + mat.m[3][2]);
}

#endif
