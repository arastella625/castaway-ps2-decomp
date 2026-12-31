#ifndef COMMON_EVECMATH_H
#define COMMON_EVECMATH_H

#include "common/EVec3.h"

// Inlined on PS2; the Wii calls PSVECDotProduct and writes the cross product out. Names ours.
inline f32 Dot(const EVec3 &a, const EVec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EVec3 Cross(const EVec3 &a, const EVec3 &b)
{
    return EVec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

#endif
