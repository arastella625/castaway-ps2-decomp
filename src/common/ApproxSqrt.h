#ifndef COMMON_APPROXSQRT_H
#define COMMON_APPROXSQRT_H

#include "common/types.h"

// Wii: ApproxSqrt(float), inlined on PS2: two Newton steps from x / 20 + 1, and 0 for x <= 0.
// One variable per step gives the game's registers; one variable reused doesn't.
static inline f32 ApproxSqrt(f32 x)
{
    if (x <= 0.0f)
        return 0.0f;
    f32 first = x * 0.05f + 1.0f;
    f32 second = (first + x / first) * 0.5f;
    f32 third = (second + x / second) * 0.5f;
    return third;
}

#endif
