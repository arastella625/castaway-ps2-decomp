#ifndef COMMON_EVEC2LENGTH_H
#define COMMON_EVEC2LENGTH_H

#include "common/EVec2.h"
#include "common/FastSqrt.h"

// Wii: Mag__5EVec2CFv, inlined on PS2.
static inline f32 Mag(const EVec2 &v)
{
    return fastsqrtf(v.x * v.x + v.y * v.y);
}

// Wii: Normalize__5EVec2Fv, inlined on PS2. A vector of length 0 stays as it is.
static inline void Normalize(EVec2 &v)
{
    f32 length = Mag(v);
    if (length != 0.0f)
        v *= 1.0f / length;
}

#endif
