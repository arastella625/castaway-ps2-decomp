#include "game/Intersection.h"

#include "common/EVec2Length.h"

void Intersection::Reset()
{
    mTime = 1.0f;
}

inline bool GetCirclePointIX(const EVec2 &center, f32 radius, const EVec2 &move, const EVec2 &point, Intersection &hit)
{
    EVec2 still(0.0f);
    return GetCircleCircleIX(center, radius, move, point, 0.0f, still, hit);
}

// The segment with its two ends, which GetCircleSegmentIX leaves out.
bool GetCircleSegmentClosedIX(const EVec2 &center, f32 radius, const EVec2 &move, const EVec2 &start,
                              const EVec2 &end, Intersection &hit, bool twoSided)
{
    bool result = GetCircleSegmentIX(center, radius, move, start, end, hit, twoSided);
    if (!result) {
        Intersection atStart;
        Intersection atEnd;
        if (GetCirclePointIX(center, radius, move, start, atStart))
            result |= hit.AssignIfCloser(atStart);
        if (GetCirclePointIX(center, radius, move, end, atEnd))
            result |= hit.AssignIfCloser(atEnd);
    }
    return result;
}

// The rectangle by two opposite corners: its four sides, then its corners when no side is met.
bool GetCircleRectangleIX(const EVec2 &center, f32 radius, const EVec2 &move, const EVec2 &a, const EVec2 &b,
                          Intersection &hit)
{
    EVec2 c(a.x, b.y);
    EVec2 d(b.x, a.y);
    bool result = false;
    Intersection side;
    if (GetCircleSegmentIX(center, radius, move, a, d, side, false))
        result = hit.AssignIfCloser(side) || result;
    if (GetCircleSegmentIX(center, radius, move, d, b, side, false))
        result = hit.AssignIfCloser(side) || result;
    if (GetCircleSegmentIX(center, radius, move, b, c, side, false))
        result = hit.AssignIfCloser(side) || result;
    if (GetCircleSegmentIX(center, radius, move, c, a, side, false))
        result = hit.AssignIfCloser(side) || result;
    if (!result) {
        if (GetCirclePointIX(center, radius, move, a, side))
            result = hit.AssignIfCloser(side) || result;
        if (GetCirclePointIX(center, radius, move, d, side))
            result = hit.AssignIfCloser(side) || result;
        if (GetCirclePointIX(center, radius, move, b, side))
            result = hit.AssignIfCloser(side) || result;
        if (GetCirclePointIX(center, radius, move, c, side))
            result = hit.AssignIfCloser(side) || result;
    }
    return result;
}

// The real roots of ax^2 + bx + c, the smaller one first, and how many there are.
// BUG: with a at 0 the one root is compared to roots[0], which nothing has set.
static inline int SolveQuadratic(f32 a, f32 b, f32 c, f32 *roots)
{
    int count = 0;
    f32 inside = b * b - a * (4.0f * c);
    if (inside < 0.0f)
        return 0;
    f32 q = fastsqrtf(inside);
    if (b < 0.0f)
        q = -q;
    q = (b + q) * -0.5f;
    if (a != 0.0f) {
        roots[0] = q / a;
        count++;
    }
    if (q != 0.0f) {
        roots[1] = c / q;
        if (roots[1] < roots[0]) {
            f32 swap = roots[1];
            roots[1] = roots[0];
            roots[0] = swap;
        }
        count++;
    }
    return count;
}
// Wii's name. Two moving circles: the first one's move at which they touch.
bool GetCircleCircleIX(const EVec2 &center, f32 radius, const EVec2 &move, const EVec2 &other, f32 otherRadius,
                       const EVec2 &otherMove, Intersection &hit)
{
    EVec2 a;
    EVec2 b;
    a = other - center;
    b = otherMove - move;
    f32 reach = otherRadius + radius;
    f32 roots[2];
    if (!SolveQuadratic(b.x * b.x + b.y * b.y, 2.0f * (a.x * b.x + a.y * b.y), a.x * a.x + a.y * a.y - reach * reach, roots))
        return false;
    if (roots[0] < -0.001f || roots[0] > 1.001f)
        return false;
    roots[0] = roots[0] >= 0.0f ? roots[0] <? 1.0f : 0.0f;
    hit.mTime = roots[0];
    a = center + move * roots[0];
    b = other + otherMove * roots[0];
    a -= b;
    hit.mNormal = a;
    Normalize(hit.mNormal);
    hit.mPos = center + hit.mNormal * radius;
    return true;
}
