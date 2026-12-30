#ifndef ENGINE_UTILITY_INTERSECT_H
#define ENGINE_UTILITY_INTERSECT_H

#include "common/EVec2.h"
#include "common/types.h"

// Whether the box from `min` to `max` reaches into the arc of this radius around `center`, facing
// `direction`; `radius` is really half the arc's angle, in radians. Wii's name, in engine/utility;
// it is in one source file there, so the header's name is ours.
bool IsRectTouchingArc(EVec2 center, EVec2 direction, f32 radius, EVec2 min, EVec2 max); // 0x459590

#endif
