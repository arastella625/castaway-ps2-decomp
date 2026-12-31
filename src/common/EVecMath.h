#ifndef COMMON_EVECMATH_H
#define COMMON_EVECMATH_H

#include "common/EVec3.h"

// Inlined on PS2; the Wii calls PSVECDotProduct. Name ours. Cross is in EVec3.h.
inline f32 Dot(const EVec3 &a, const EVec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

#endif
