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
    // Wii: functions, inlined on PS2 (AwarenessManager::GetFirstNodeRotation).
    f32 &operator[](int i) { return (&x)[i]; }
    const f32 &operator[](int i) const { return (&x)[i]; }
    EVec3 &operator+=(const EVec3 &other)
    {
        x += other.x;
        y += other.y;
        z += other.z;
        return *this;
    }
    // Wii: __ami__5EVec3FRC5EVec3 (ERoomWall::GetWallDims).
    EVec3 &operator-=(const EVec3 &other)
    {
        x -= other.x;
        y -= other.y;
        z -= other.z;
        return *this;
    }
    // Wii: __amu__5EVec3Ff.
    EVec3 &operator*=(f32 s)
    {
        x *= s;
        y *= s;
        z *= s;
        return *this;
    }
    // Wii: Set__5EVec3Ffff.
    void Set(f32 x_, f32 y_, f32 z_)
    {
        x = x_;
        y = y_;
        z = z_;
    }

    void ToU8s(u8 *out) const;  // 0x3DF4A8
    void ToS8s(s8 *out) const;  // 0x3DF508
    void FromS8s(const s8 *in); // 0x3DF568
    void Set(f32 v) { x = y = z = v; } // Wii: Set__5EVec3Ff
    f32 MagSq() const { return x * x + y * y + z * z; } // Wii: MagSq__5EVec3CFv
};

inline EVec3 operator+(const EVec3 &a, const EVec3 &b) { return EVec3(a.x + b.x, a.y + b.y, a.z + b.z); }
inline EVec3 operator-(const EVec3 &a, const EVec3 &b) { return EVec3(a.x - b.x, a.y - b.y, a.z - b.z); }
inline EVec3 operator-(const EVec3 &v) { return EVec3(-v.x, -v.y, -v.z); }
// Wii: operator/, the cross product (ERLevel::ShadowSetup). Name ours.
inline EVec3 Cross(const EVec3 &a, const EVec3 &b)
{
    return EVec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
inline bool operator!=(const EVec3 &a, const EVec3 &b) { return !(a.x == b.x && a.y == b.y && a.z == b.z); }
inline bool operator==(const EVec3 &a, const EVec3 &b) { return a.x == b.x && a.y == b.y && a.z == b.z; }
inline EVec3 operator*(f32 s, const EVec3 &v) { return EVec3(s * v.x, s * v.y, s * v.z); }
// Wii: __ml__5EVec3CFf.
inline EVec3 operator*(const EVec3 &v, f32 s) { return EVec3(v.x * s, v.y * s, v.z * s); }

// Wii: __dv__5EVec3CFf.
inline EVec3 operator/(const EVec3 &v, f32 s)
{
    f32 inverse = 1.0f / s;
    return EVec3(v.x * inverse, v.y * inverse, v.z * inverse);
}
// Wii: __ml__5EVec3CFRC5EVec3, component by component.
inline EVec3 operator*(const EVec3 &a, const EVec3 &b) { return EVec3(a.x * b.x, a.y * b.y, a.z * b.z); }

STATIC_ASSERT(EVec3_size, sizeof(EVec3) == 0xc);

// Wii: EMat4, rows of four, with a translation in the last row. The members that build a matrix
// return it. PS2 copies one as four quadwords (E3DWindow::SetLookAt, 0x402DE8), so it is aligned
// to 16 bytes.
struct EMat4 {
    f32 m[4][4];

    EMat4 &Fill(f32 v);                       // 0x3DB540, our name
    void GetColumn(int column, EVec3 &out);   // 0x3DB588
    const EMat4 &Transpose(const EMat4 &source); // 0x3DB5C8
    EMat4 &Transpose();                       // 0x3DB618
    EMat4 &Id();                              // 0x3DB680
    EMat4 &Translate(const EVec3 &offset);    // 0x3DB6D0
    EMat4 &Scale(const EVec3 &scale);         // 0x3DB740
    f32 GetScaleX();                          // 0x3DB7A8
    f32 GetScaleY();                          // 0x3DB7F0
    EMat4 &RotateX(f32 angle);                // 0x3DB840
    EMat4 &RotateY(f32 angle);                // 0x3DB8E8
    EMat4 &RotateZ(f32 angle);                // 0x3DB990
    EMat4 &PostRotateX(f32 angle);            // 0x3DBA40
    EMat4 &PostRotateY(f32 angle);            // 0x3DBB38
    EMat4 &PreRotateZ(f32 angle);             // 0x3DBC28
    EMat4 &PreTranslate(const EVec3 &offset); // 0x3DB380
    EMat4 &PostRotateZ(f32 angle);            // 0x3DBCF0
    EMat4 &PostTranslate(const EVec3 &offset); // 0x3DBDE0
    EMat4 &Rotate(const EVec3 &axis, f32 angle); // 0x3C7C98
    EMat4 &PostScale(const EVec3 &scale);     // 0x3C7DA8
    // Wii's three-float forms, inlined on PS2 (H2DTarget::Draw).
    EMat4 &Scale(f32 x, f32 y, f32 z) { return Scale(EVec3(x, y, z)); }
    EMat4 &PostScale(f32 x, f32 y, f32 z) { return PostScale(EVec3(x, y, z)); }
    EMat4 &PostTranslate(f32 x, f32 y, f32 z) { return PostTranslate(EVec3(x, y, z)); }
    EMat4 &Normalize();                       // 0x3C77C0  Wii's name
    EMat4 &BlendQuat(f32 amount, const EMat4 &from, const EMat4 &to); // 0x3C8320
    f32 ExtractAxisRotation(const EVec3 &axis) const; // 0x3DBF58
    void Mult4x4(const EMat4 &a, const EMat4 &b); // 0x3DB2C8
    // Wii: the angle in degrees, the aspect, and the near and far distances.
    EMat4 &Projection(f32 fieldOfView, f32 aspect, f32 nearPlane, f32 farPlane); // 0x3DBFD0
    EMat4 &Ortho(f32 left, f32 right, f32 bottom, f32 top, f32 nearPlane, f32 farPlane); // 0x3DC0D8
    EMat4 &Normalize();                       // 0x3C77C0
    bool Invert(const EMat4 &source);         // 0x3C7878
    void GetLookAtPos(EVec3 &eye, EVec3 &at, EVec3 &up); // 0x3C7E70  Wii's name
    EMat4 &LookAtPos(const EVec3 &eye, const EVec3 &at, const EVec3 &up); // 0x3C7F50
    EMat4 &LookAtDirect(const EVec3 &from, const EVec3 &to, f32 amount); // 0x3C81C0  Wii's name
    EMat4 &LookAt(const EVec3 &eye, const EVec3 &at, const EVec3 &up); // 0x3DBF90  Wii's name: its inverse
    f32 GetMaxScale() const;                  // 0x3DBE18
    EVec3 ToEulerXYZ() const;                 // 0x3C8490
    void GetHPR(f32 &heading, f32 &pitch, f32 &roll); // 0x3DBEB8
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

    // Wii: __vc__5EMat4Fi and its const form, a row. Defined in EVec4.h.
    inline struct EVec4 &operator[](int row);
    inline const struct EVec4 &operator[](int row) const;

    EVec3 operator*(const EVec3 &v) const
    {
        return EVec3(v.x * m[0][0] + v.y * m[1][0] + v.z * m[2][0] + m[3][0],
                     v.x * m[0][1] + v.y * m[1][1] + v.z * m[2][1] + m[3][1],
                     v.x * m[0][2] + v.y * m[1][2] + v.z * m[2][2] + m[3][2]);
    }

    // Wii: VectorRotate__5EMat4CFRC5EVec3, the same without the last row.
    EVec3 VectorRotate(const EVec3 &v) const
    {
        EVec3 r;
        r.Set(v.x * m[0][0] + v.y * m[1][0] + v.z * m[2][0],
              v.x * m[0][1] + v.y * m[1][1] + v.z * m[2][1],
              v.x * m[0][2] + v.y * m[1][2] + v.z * m[2][2]);
        return r;
    }

    // Wii's take only the scale; these also take where the answer goes.
    void PreScale(EMat4 &result, f32 scale) const;          // 0x3DB1D8
    void PreScale(EMat4 &result, const EVec3 &scale) const; // 0x3DB248
    void PreScale(f32 scale) { PreScale(*this, scale); }
    EMat4 &PreScale(const EVec3 &scale)
    {
        PreScale(*this, scale);
        return *this;
    }
    // The same, out of line: 0x1757D0 calls 0x3DB248 and returns this. InteractorVisualizer's
    // DrawBeam calls this copy instead of inlining it.
    EMat4 &PreScaleOutOfLine(const EVec3 &scale); // 0x1757D0
} __attribute__((aligned(16)));

inline EVec3 operator*(const EVec3 &v, const EMat4 &mat)
{
    return EVec3(v.x * mat.m[0][0] + v.y * mat.m[1][0] + v.z * mat.m[2][0] + mat.m[3][0],
                 v.x * mat.m[0][1] + v.y * mat.m[1][1] + v.z * mat.m[2][1] + mat.m[3][1],
                 v.x * mat.m[0][2] + v.y * mat.m[1][2] + v.z * mat.m[2][2] + mat.m[3][2]);
}

// Wii: __amu__FR5EVec3RC5EMat4.
inline EVec3 &operator*=(EVec3 &v, const EMat4 &mat)
{
    v = v * mat;
    return v;
}

#endif
