#include "common/EVec2.h"

// Wii: Intersection, where a moving circle meets something. Names ours.
class Intersection {
public:
    EVec2 mPos;    // 0x00
    EVec2 mNormal; // 0x08
    f32 mTime;     // 0x10  along the move, 0 to 1

    Intersection() { Reset(); }
    void Reset(); // 0x346970
    bool AssignIfCloser(const Intersection &other)
    {
        if (mTime > other.mTime) {
            *this = other;
            return true;
        }
        return false;
    }
};

// Wii's names. The two circles, the first one's move and where they meet.
bool GetCircleCircleIX(const EVec2 &center, f32 radius, const EVec2 &move, const EVec2 &other, f32 otherRadius,
                       const EVec2 &otherMove, Intersection &hit); // 0x32F538
bool GetCircleSegmentIX(const EVec2 &center, f32 radius, const EVec2 &move, const EVec2 &start, const EVec2 &end,
                        Intersection &hit, bool twoSided); // 0x32F878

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
