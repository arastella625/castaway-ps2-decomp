#ifndef COMMON_EVEC2_H
#define COMMON_EVEC2_H

#include "common/types.h"

struct EVec2 {
    f32 x, y;

    EVec2() {}
    // Wii: __ct__5EVec2Ff, both components the same.
    explicit EVec2(f32 v) { x = y = v; }
    EVec2(f32 x_, f32 y_) : x(x_), y(y_) {}
    // Proven by InteractorInfo's copy, float by float, in vector<InteractorInfo>::reserve.
    EVec2(const EVec2 &v) : x(v.x), y(v.y) {}
    EVec2 operator*(f32 s) const { return EVec2(x * s, y * s); }
    // Wii: __pl, __mi and __amu of EVec2 (DrawBPWallCaps).
    EVec2 operator+(const EVec2 &v) const { return EVec2(x + v.x, y + v.y); }
    EVec2 operator-(const EVec2 &v) const { return EVec2(x - v.x, y - v.y); }
    // Wii: __eq__5EVec2CFRC5EVec2 (UpdateRaycastElevations).
    bool operator==(const EVec2 &v) const { return x == v.x && y == v.y; }
    EVec2 &operator*=(f32 s)
    {
        x *= s;
        y *= s;
        return *this;
    }
    // Wii: __ami__5EVec2FRC5EVec2.
    EVec2 &operator-=(const EVec2 &v)
    {
        x -= v.x;
        y -= v.y;
        return *this;
    }
};
STATIC_ASSERT(EVec2_size, sizeof(EVec2) == 8);

class RaycastLastHit;

// Wii: CollisionMap, the free-movement grid. Only the checks other files make are declared.
class CollisionMap {
public:
    // Wii: IsLocationGood(const EVec2 &, bool ghost, bool).
    static bool IsLocationGood(const EVec2 &location, bool ghost, bool a); // 0x3157A8
    // Whether a circle moved from one point to the other meets a wall; `hit` is where. Wii's name.
    static bool DoesCollideEnvironment(const EVec2 &from, const EVec2 &to, f32 radius, bool a, bool b,
                                       bool c, EVec2 &hit, RaycastLastHit *last); // 0x314D90
    // The same against the objects. Wii's name.
    static bool DoesCollideObject(const EVec2 &from, const EVec2 &to, f32 radius, bool a,
                                  EVec2 &hit); // 0x316410
};

#endif
