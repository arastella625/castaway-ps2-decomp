#ifndef GAME_ESIMSCAMMATH_H
#define GAME_ESIMSCAMMATH_H

#include "common/EVec3Length.h"
#include "game/animation/SAnimator2.h"
#include "game/animation/TweakTools.h"

// Normalize for a vector whose z has just been cleared: the length leaves z out. Name ours; the Wii
// calls Normalize. GCC only drops the term by itself with -ffast-math.
static inline void NormalizeFlat(EVec3 &v)
{
    f32 z = v.z;
    f32 length = MagXY(v);
    if (length != 0.0f) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
        v.z = z;
    }
}

// Wii: ANGLE_DTOR.
static inline f32 ANGLE_DTOR(f32 degrees)
{
    return degrees * 0.017453294f;
}

// The two on a vector only just made, which the Wii's member can take and a reference can't.
static inline const EVec3 &NormalizeNew(const EVec3 &v)
{
    Normalize((EVec3 &)v);
    return v;
}
static inline const EVec3 &NormalizeFlatNew(const EVec3 &v)
{
    NormalizeFlat((EVec3 &)v);
    return v;
}

// The body of GetZoomBasedHeightOffset, which PS2 also inlines (ESimsCam::SetWinPos). Name ours.
static inline f32 ZoomBasedHeightOffset(f32 zoom)
{
    if (zoom >= TerrainCameraTweakTool::kHomeLotSimCamMinZoom)
        return 0.0f;
    if (zoom < TerrainCameraTweakTool::kHomeLotSimCamMinZoomForHeightOffset)
        return TerrainCameraTweakTool::kZoomBasedHeightOffset;
    f32 ratio = (zoom - TerrainCameraTweakTool::kHomeLotSimCamMinZoomForHeightOffset)
        / (TerrainCameraTweakTool::kHomeLotSimCamMinZoom - TerrainCameraTweakTool::kHomeLotSimCamMinZoomForHeightOffset);
    return (1.0f - ratio) * TerrainCameraTweakTool::kZoomBasedHeightOffset;
}

// Wii: ANGLE_RTOD.
static inline f32 ANGLE_RTOD(f32 angle)
{
    return angle * 57.295776f;
}

extern f32 _dt; // 0x49FDC4

// Wii: InterpolateSmooth, in an unnamed namespace there. Moves a value towards another one and
// says whether it has arrived.
template <class T>
inline bool InterpolateSmooth(T *value, const T &to, f32 speed, f32 seconds)
{
    f32 distance = to - *value;
    if (CallFabsf(distance) > 0.01f) {
        f32 step = distance * speed * seconds;
        if (CallFabsf(step) > CallFabsf(distance))
            step = distance;
        *value += step;
        return false;
    }
    *value = to;
    return true;
}

// The frame's time, from 0 to a quarter of a second.
static inline f32 GetCameraSeconds()
{
    f32 seconds = _dt;
    return seconds >= 0.0f ? seconds <? 0.25f : 0.0f;
}

#endif
