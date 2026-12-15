#ifndef COMMON_EVEC3_H
#define COMMON_EVEC3_H

#include "common/types.h"

typedef unsigned int u128 __attribute__((mode(TI)));

struct EVec3 {
    f32 x, y, z;

    EVec3() {}
    EVec3(f32 x_, f32 y_, f32 z_) : x(x_), y(y_), z(z_) {}
    EVec3(const EVec3 &other) : x(other.x), y(other.y), z(other.z) {}
    // Wii: __ct__5EVec3Ff, all three components the same.
    explicit EVec3(f32 v) { x = y = z = v; }
    EVec3 &operator+=(const EVec3 &other)
    {
        x += other.x;
        y += other.y;
        z += other.z;
        return *this;
    }
    EVec3 operator+(const EVec3 &other) const
    {
        return EVec3(x + other.x, y + other.y, z + other.z);
    }
};
STATIC_ASSERT(EVec3_size, sizeof(EVec3) == 0xc);

// Rows of four. Only what routing and Snap use.
struct EMat4 {
    f32 m[4][4];

    EMat4() {}
    EMat4(const EMat4 &other); // 0x11D0B8  out of line on PS2 too
    // A row at a time, through the 128-bit registers (SequenceManager's SetDrawMatrix calls).
    EMat4 &operator=(const EMat4 &other)
    {
        u128 *to = (u128 *)this;
        const u128 *from = (const u128 *)&other;
        to[0] = from[0];
        to[1] = from[1];
        to[2] = from[2];
        to[3] = from[3];
        return *this;
    }

    EVec3 operator*(const EVec3 &v) const
    {
        return EVec3(v.x * m[0][0] + v.y * m[1][0] + v.z * m[2][0] + m[3][0],
                     v.x * m[0][1] + v.y * m[1][1] + v.z * m[2][1] + m[3][1],
                     v.x * m[0][2] + v.y * m[1][2] + v.z * m[2][2] + m[3][2]);
    }

    // Wii's take only the scale; these also take where the answer goes.
    void PreScale(EMat4 &result, f32 scale) const;          // 0x3DB1D8
    void PreScale(EMat4 &result, const EVec3 &scale) const; // 0x3DB248
    void PreScale(f32 scale) { PreScale(*this, scale); }
    void PreScale(const EVec3 &scale) { PreScale(*this, scale); }
    void Id();                               // 0x3DB680
    void PostTranslate(const EVec3 &offset); // 0x3DBDE0
    void PostRotateZ(f32 angle);             // 0x3DBCF0
};

inline EVec3 operator*(const EVec3 &v, const EMat4 &mat)
{
    return EVec3(v.x * mat.m[0][0] + v.y * mat.m[1][0] + v.z * mat.m[2][0] + mat.m[3][0],
                 v.x * mat.m[0][1] + v.y * mat.m[1][1] + v.z * mat.m[2][1] + mat.m[3][1],
                 v.x * mat.m[0][2] + v.y * mat.m[1][2] + v.z * mat.m[2][2] + mat.m[3][2]);
}

#endif
