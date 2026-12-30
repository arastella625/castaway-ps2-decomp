#ifndef COMMON_EVEC4_H
#define COMMON_EVEC4_H

#include "common/types.h"
#include "common/EVec3.h"

// Wii: EVec4, four floats. Wii has the constructor from an EVec3 (w = 1) and a conversion
// to EVec3& that the colour setters use.
struct EVec4 {
    f32 x, y, z, w;

    EVec4() {}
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
};
STATIC_ASSERT(EVec4_size, sizeof(EVec4) == 0x10);

#endif
