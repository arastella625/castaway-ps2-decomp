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
};
STATIC_ASSERT(EVec2_size, sizeof(EVec2) == 8);

// Wii: CollisionMap, the free-movement grid. Only the check TestPlace makes is declared.
class CollisionMap {
public:
    // Wii: IsLocationGood(const EVec2 &, bool ghost, bool).
    static bool IsLocationGood(const EVec2 &location, bool ghost, bool a); // 0x3157A8
};

#endif
