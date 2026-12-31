#ifndef GAME_CURSORHIGHLIGHT_H
#define GAME_CURSORHIGHLIGHT_H

#include "common/types.h"

// What ESim::DrawCursorHighLight and ISimsObjectModel's have in common.

// The highlight takes 0.4 seconds from one size to the other.
const f32 kCursorTime = 0.4f;

// Wii's names, inlined on PS2.
static inline f32 HermiteBlend(f32 t)
{
    return -2.0f * t * t * t + 3.0f * t * t;
}
static inline f32 BlendFloat(f32 t, f32 from, f32 to)
{
    return from + t * (to - from);
}

#endif
