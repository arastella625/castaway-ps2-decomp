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

// Wii: MagSq__5EVec2CFv, inlined on PS2, as is SolveQuadratic.
static inline f32 MagSq(const EVec2 &v)
{
    return v.x * v.x + v.y * v.y;
}

// Wii: Normalize__5EVec2Fv, inlined on PS2.
static inline void Normalize(EVec2 &v)
{
    f32 length = Mag(v);
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline f32 Sqr(f32 v) { return v * v; }

// The real roots of a t^2 + b t + c, the smaller one first, and how many there are.
// BUG: with a at 0 the one root is compared to roots[0], which nothing has set.
static inline int SolveQuadratic(f32 a, f32 b, f32 c, f32 *roots)
{
    int count = 0;
    f32 discriminant = b * b - a * (4.0f * c);
    if (discriminant < 0.0f)
        return 0;
    f32 q = fastsqrtf(discriminant);
    if (b < 0.0f)
        q = -q;
    q = -0.5f * (b + q);
    if (a != 0.0f) {
        roots[0] = q / a;
        count++;
    }
    if (q != 0.0f) {
        roots[1] = c / q;
        if (roots[1] < roots[0]) {
            f32 smaller = roots[1];
            roots[1] = roots[0];
            roots[0] = smaller;
        }
        count++;
    }
    return count;
}

// Where two moving circles first touch. The time along the move may be a thousandth outside.
bool GetCircleCircleIX(const EVec2 &center, f32 radius, const EVec2 &move, const EVec2 &other, f32 otherRadius,
                       const EVec2 &otherMove, Intersection &hit)
{
    EVec2 point;
    EVec2 otherPoint;
    point = other - center;
    otherPoint = otherMove - move;
    f32 a = MagSq(otherPoint);
    f32 b = 2.0f * Dot(point, otherPoint);
    f32 c = MagSq(point) - Sqr(otherRadius + radius);
    f32 times[2];
    if (!SolveQuadratic(a, b, c, times))
        return false;
    if (times[0] < -0.001f || times[0] > 1.001f)
        return false;
    times[0] = times[0] >= 0.0f ? times[0] <? 1.0f : 0.0f;
    hit.mTime = times[0];
    point = center + move * times[0];
    otherPoint = other + otherMove * times[0];
    point -= otherPoint;
    hit.mNormal = point;
    Normalize(hit.mNormal);
    hit.mPos = center + hit.mNormal * radius;
    return true;
}
