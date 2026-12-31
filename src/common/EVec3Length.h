#ifndef COMMON_EVEC3LENGTH_H
#define COMMON_EVEC3LENGTH_H

#include "common/EVec3.h"
#include "common/FastSqrt.h"

extern "C" f32 acosf(f32 x);

// Wii: Mag__5EVec3CFv, inlined on PS2.
static inline f32 Mag(const EVec3 &v)
{
    return fastsqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

// Wii: Normalize__5EVec3Fv, inlined on PS2. A vector of length 0 stays as it is.
static inline void Normalize(EVec3 &v)
{
    f32 length = Mag(v);
    if (length != 0.0f)
        v *= 1.0f / length;
}

// The same two for the length on the ground alone; names ours. The Wii calls Mag and Normalize after
// clearing z, and PS2 leaves z out of the sum (ESimsCam::CalcPitch, CalcZAxisTheta).
static inline f32 MagXY(const EVec3 &v)
{
    return fastsqrtf(v.x * v.x + v.y * v.y);
}

static inline void NormalizeXY(EVec3 &v)
{
    f32 length = MagXY(v);
    if (length != 0.0f) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
    }
}

#endif
