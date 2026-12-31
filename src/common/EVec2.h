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
    // Wii: Set__5EVec2Fff.
    void Set(f32 x_, f32 y_)
    {
        x = x_;
        y = y_;
    }
    EVec2 operator*(f32 s) const { return EVec2(x * s, y * s); }
    // Wii: __pl, __mi and __amu of EVec2 (DrawBPWallCaps).
    EVec2 operator+(const EVec2 &v) const { return EVec2(x + v.x, y + v.y); }
    EVec2 operator-(const EVec2 &v) const { return EVec2(x - v.x, y - v.y); }
    EVec2 operator-() const { return EVec2(-x, -y); }
    // Wii: __eq__5EVec2CFRC5EVec2 (UpdateRaycastElevations).
    bool operator==(const EVec2 &v) const { return x == v.x && y == v.y; }
    // Wii: __adv__5EVec2Ff, by the reciprocal (sidestepAlongNode).
    EVec2 &operator/=(f32 s)
    {
        f32 inverse = 1.0f / s;
        x *= inverse;
        y *= inverse;
        return *this;
    }
    EVec2 &operator*=(f32 s)
    {
        x *= s;
        y *= s;
        return *this;
    }
    // Wii: __apl__5EVec2FRC5EVec2 (AptWord::Draw).
    EVec2 &operator+=(const EVec2 &v)
    {
        x += v.x;
        y += v.y;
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

// Wii: __ml__FfRC5EVec2.
inline EVec2 operator*(f32 s, const EVec2 &v) { return EVec2(s * v.x, s * v.y); }

class RaycastLastHit;

// Wii: CollisionMap, the free-movement grid. Only the checks other files make are declared.
class CollisionMap {
public:
    static void ResetCollisionMap(); // 0x346980  Wii's name
    // Wii: IsLocationGood(const EVec2 &, bool ghost, bool).
    static bool IsLocationGood(const EVec2 &location, bool ghost, bool a); // 0x3157A8
    // Whether a circle moved from one point to the other meets a wall; `hit` is where. Wii's name.
    static bool DoesCollideEnvironment(const EVec2 &from, const EVec2 &to, f32 radius, bool slide, bool ghost,
                                       bool checkMesh, EVec2 &hit, RaycastLastHit *last); // 0x314D90
    static bool IsMoveBlocked(const struct EVec3 &pos, int row, int column, bool ghost, bool checkMesh,
                              bool &unroutable, int segment); // 0x3161E0  Wii's name
    // The same against the objects. Wii's name.
    static bool DoesCollideObject(const EVec2 &from, const EVec2 &to, f32 radius, bool a,
                                  EVec2 &hit); // 0x316410
    static void HandleDiagonalCollision(EVec2 &location, f32 radius); // 0x3158E8  Wii's name
    static bool IsMeshUnroutable(const struct EVec3 &pos); // 0x346990  Wii's name
    // Wii's names. The edge of the routable ground between two hits.
    static bool TestForRoutingBoundary(const RaycastLastHit &good, const RaycastLastHit &bad,
                                       f32 &radius, EVec2 &edge); // 0x315AA8
    static void FindRoutingBoundary(int steps, const RaycastLastHit &good, RaycastLastHit &bad,
                                    f32 radius, const struct EVec3 &direction, EVec2 &edge); // 0x315E88
    static RaycastLastHit m_lastHit;                       // 0x513C00  Wii's name
};

#endif
