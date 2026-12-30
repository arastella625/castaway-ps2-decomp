#ifndef GAME_SIMULATOR_UTILITY_IRECT_H
#define GAME_SIMULATOR_UTILITY_IRECT_H

#include "common/eastl.h"
#include "common/types.h"

// Wii: IPoint. FindInterfacePoint fills mX from a rectangle's left and right.
struct IPoint {
    int mX; // 0x0
    int mY; // 0x4

    IPoint() {}
    // Written out: it makes the compiler return a point in memory (FindInterfacePoint).
    ~IPoint() {}
};

// Wii: IRect. The order is a Macintosh Rect's: IsEmpty tests +0 against +8 and +4 against +0xc.
class IRect {
public:
    int mTop;    // 0x0
    int mLeft;   // 0x4
    int mBottom; // 0x8
    int mRight;  // 0xc

    IRect() {}
    ~IRect() {}
    int IsEmpty() const
    {
        if (mTop >= mBottom || mLeft >= mRight)
            return 1;
        return 0;
    }
    // Wii: this one lies in other.
    int IsContained(const IRect *other) const
    {
        return mBottom <= other->mBottom && mTop >= other->mTop && mLeft >= other->mLeft &&
               mRight <= other->mRight;
    }
    void Set(int top, int left, int bottom, int right)
    {
        mTop = top;
        mLeft = left;
        mBottom = bottom;
        mRight = right;
    }
    void Inflate(int x, int y)
    {
        mLeft -= x;
        mRight += x;
        mTop -= y;
        mBottom += y;
    }
    void Offset(int x, int y)
    {
        mTop += y;
        mBottom += y;
        mLeft += x;
        mRight += x;
    }
    // Wii's name. False and all zeros when the two don't meet, and also when one is empty and
    // inside the other.
    int Intersect(const IRect *a, const IRect *b); // 0x2604E0
};

// Wii: PenaltyRect, a rectangle of floor and what crossing it costs.
class PenaltyRect : public IRect {
public:
    int mPenalty; // 0x10  0x7fffffff is a wall

    PenaltyRect() {}
    PenaltyRect(int left, int top, int right, int bottom, int penalty) : mPenalty(penalty)
    {
        mLeft = left;
        mRight = right;
        mTop = top;
        mBottom = bottom;
    }
    PenaltyRect(const IRect *rect, int penalty) : IRect(*rect), mPenalty(penalty) {}
};

// Gives a list's memory back by swapping it with an empty one. An inline function in the game too:
// SpacePartition::Deallocate's five swaps written out would not share their stack. Name ours.
template <class List>
inline void FreeList(List &list)
{
    (List(eastl::allocator(0))).swap(list);
}

#endif
