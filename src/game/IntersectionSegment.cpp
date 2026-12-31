#include "game/Intersection.h"
#include "common/FastSqrt.h"

// Wii: Mag__5EVec2CFv, inlined on PS2.
static inline f32 Mag(const EVec2 &v)
{
    return fastsqrtf(v.x * v.x + v.y * v.y);
}

// Wii: __ml__5EVec2CFRC5EVec2, the dot product.
static inline f32 Dot(const EVec2 &a, const EVec2 &b)
{
    return a.x * b.x + a.y * b.y;
}

// Where a moving circle first touches a segment, its ends left out. Both the time along the move and
// the place along the segment may be a thousandth outside.
bool GetCircleSegmentIX(const EVec2 &center, f32 radius, const EVec2 &move, const EVec2 &start, const EVec2 &end,
                        Intersection &hit, bool twoSided)
{
    EVec2 point;
    EVec2 segment;
    EVec2 normal;
    segment = end - start;
    normal.Set(segment.y, -segment.x);
    f32 scale = 1.0f / Mag(normal);
    normal *= scale;
    f32 speed = Dot(move, normal);
    if (twoSided && speed > 0.0f) {
        normal = -normal;
        speed = -speed;
    }
    if (speed >= 0.0f)
        return false;
    point = center + normal * -radius;
    EVec2 offset;
    offset = point - start;
    f32 time = Dot(offset, normal) / -speed;
    if (time < -0.001f || time > 1.001f)
        return false;
    time = time >= 0.0f ? time <? 1.0f : 0.0f;
    point = point + move * time;
    offset = point - start;
    f32 along = Dot(segment, offset) * scale * scale;
    if (along < -0.001f || along > 1.001f)
        return false;
    hit.mTime = time;
    hit.mNormal = normal;
    hit.mPos = point;
    return true;
}
