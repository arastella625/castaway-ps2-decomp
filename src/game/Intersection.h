#ifndef GAME_INTERSECTION_H
#define GAME_INTERSECTION_H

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
bool GetCircleRectangleIX(const EVec2 &center, f32 radius, const EVec2 &move, const EVec2 &a, const EVec2 &b,
                          Intersection &hit); // 0x32FB68

#endif
