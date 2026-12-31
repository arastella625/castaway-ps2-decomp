#ifndef GAME_LEVEL_LIGHTCOLOR_H
#define GAME_LEVEL_LIGHTCOLOR_H

#include "common/EVec3.h"

// Wii's name: how bright a colour looks.
static inline f32 CalcColorIntensity(const EVec3 &color)
{
    return color.x * 0.3f + color.y * 0.59f + color.z * 0.11f;
}

#endif
