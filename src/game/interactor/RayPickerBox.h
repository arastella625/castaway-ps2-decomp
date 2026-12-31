#ifndef GAME_INTERACTOR_RAYPICKERBOX_H
#define GAME_INTERACTOR_RAYPICKERBOX_H

#include "game/interactor/RayPicker.h"

#ifndef FLT_MAX
#define FLT_MAX 3.40282347e+38F
#endif

extern "C" f32 CallFabsf(f32 x) __asm__("fabsf"); // 0x35D6E8

inline bool RayPicker::IntersectRayAABB(EVec3 from, const EVec3 &dir, const EBound3 &box, f32 &distance, EVec3 &hit)
{
    f32 enter = -FLT_MAX;
    f32 leave = FLT_MAX;
    for (int i = 0; i < 3; i++) {
        if (CallFabsf(dir[i]) < 0.0001f) {
            if (from[i] < box.mMin[i] || from[i] > box.mMax[i])
                return false;
        } else {
            f32 a = (box.mMin[i] - from[i]) / dir[i];
            f32 b = (box.mMax[i] - from[i]) / dir[i];
            if (a > b) {
                f32 swap = a;
                a = b;
                b = swap;
            }
            if (a > enter)
                enter = a;
            if (b < leave)
                leave = b;
            if (leave < 0.0f || enter > leave)
                return false;
        }
    }
    distance = leave;
    hit = from + dir * leave;
    return true;
}

#endif
