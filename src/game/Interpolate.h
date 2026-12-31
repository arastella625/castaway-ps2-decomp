#ifndef GAME_INTERPOLATE_H
#define GAME_INTERPOLATE_H

#include "common/EVec3.h"

// Wii: both in an unnamed namespace, for ESimsCam.

// Moves a value towards another one and says whether it has arrived.
template <class T> bool InterpolateSmooth(T *value, const T &to, f32 speed, f32 seconds);

// The value at x on the line from (x0, from) to (x1, to), which goes on level at both ends.
template <class T> T InterpolateLinear(const T &from, const T &to, f32 x0, f32 x1, f32 x)
{
    if (x1 < x)
        return to;
    if (x < x0)
        return from;
    return from + (to - from) * (x - x0) / (x1 - x0);
}

#endif
