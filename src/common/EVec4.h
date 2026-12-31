#ifndef COMMON_EVEC4_H
#define COMMON_EVEC4_H

#include "base/core/engine/dependencies/EAHeap.h"
#include "common/types.h"
#include "common/EVec3.h"
#include "common/FastSqrt.h"

// Wii: EVec4, four floats. Wii has the constructor from an EVec3 (w = 1) and a conversion
// to EVec3& that the colour setters use.
struct EVec4 {
    f32 x, y, z, w;

    EVec4() {}
    // Wii: __nw__5EVec4FUl and the matching delete: 16-aligned, on the main heap.
    static void *operator new(unsigned int size)
    {
        return MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0);
    }
    static void operator delete(void *vector) { MainHeap()->Free(vector); }
    // All four the same, as EVec2 has (ERFont's constructor).
    explicit EVec4(f32 v) { x = y = z = w = v; }
    EVec4(f32 x_, f32 y_, f32 z_, f32 w_) : x(x_), y(y_), z(z_), w(w_) {}
    // Wii: __ct__5EVec4FRC5EVec4. Written out, so a returned EVec4 is copied float by float
    // (IconItem::GetColor).
    EVec4(const EVec4 &other) : x(other.x), y(other.y), z(other.z), w(other.w) {}
    EVec4(const EVec3 &v) : x(v.x), y(v.y), z(v.z), w(1.0f) {}
    operator EVec3 &() const { return *(EVec3 *)this; }
    void Set(f32 x_, f32 y_, f32 z_, f32 w_)
    {
        x = x_;
        y = y_;
        z = z_;
        w = w_;
    }
    // Wii: Clamp__5EVec4Fff, inlined on PS2 (WeatherManager::SetFogLevel).
    void Clamp(f32 low, f32 high)
    {
        f32 *value = &x;
        for (int i = 0; i < 4; i++)
            value[i] = low <= value[i] ? value[i] <? high : low;
    }
    // Wii: __as__5EVec4, a written-out copy. PS2 copies float by float through it
    // (TextBaseItem::SetColor); the implicit one would copy as two doublewords.
    EVec4 &operator=(const EVec4 &other)
    {
        x = other.x;
        y = other.y;
        z = other.z;
        w = other.w;
        return *this;
    }
    // Wii: __as__5EVec4Ff, all four the same (EMaterial's constructor).
    EVec4 &operator=(f32 v)
    {
        x = v;
        y = v;
        z = v;
        w = v;
        return *this;
    }
    EVec4 &operator*=(f32 s)
    {
        x *= s;
        y *= s;
        z *= s;
        w *= s;
        return *this;
    }
    f32 MagSq() const { return x * x + y * y + z * z + w * w; }
    f32 Mag() const { return fastsqrtf(MagSq()); }
    // All four, as EMat4::ToEulerXYZ does to its rows.
    EVec4 &Normalize()
    {
        f32 mag = Mag();
        if (mag != 0.0f)
            *this *= 1.0f / mag;
        return *this;
    }
    // Wii: __vc__5EVec4Fi.
    f32 &operator[](int index) { return (&x)[index]; }
    const f32 &operator[](int index) const { return (&x)[index]; }
    // Wii: __ml__5EVec4CFf, __apl__5EVec4FRC5EVec4 and Mult__5EVec4FRC5EVec4RC5EVec4, inline here.
    EVec4 operator*(f32 s) const { return EVec4(x * s, y * s, z * s, w * s); }
    // Wii: __pl__5EVec4CFRC5EVec4 (AptShaderWord::Draw); written out in E3DWindow::TransformToWorld.
    EVec4 operator+(const EVec4 &v) const { return EVec4(x + v.x, y + v.y, z + v.z, w + v.w); }
    EVec4 operator-(const EVec4 &v) const { return EVec4(x - v.x, y - v.y, z - v.z, w - v.w); }
    EVec4 &operator+=(const EVec4 &other)
    {
        x += other.x;
        y += other.y;
        z += other.z;
        w += other.w;
        return *this;
    }
    // Wii: __amu__5EVec4Ff (EvaluateLightAtVertices' corners by a wall).
    EVec4 &operator*=(f32 s)
    {
        x *= s;
        y *= s;
        z *= s;
        w *= s;
        return *this;
    }
    void Mult(const EVec4 &a, const EVec4 &b) { *this = EVec4(a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w); }
};
STATIC_ASSERT(EVec4_size, sizeof(EVec4) == 0x10);

inline EVec4 operator*(f32 s, const EVec4 &v) { return EVec4(s * v.x, s * v.y, s * v.z, s * v.w); }

inline EVec4 &EMat4::operator[](int row) { return *(EVec4 *)m[row]; }
inline const EVec4 &EMat4::operator[](int row) const { return *(const EVec4 *)m[row]; }

#endif
