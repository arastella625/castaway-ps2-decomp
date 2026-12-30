#include "game/simulator/utility/IRect.h"

int IRect::Intersect(const IRect *a, const IRect *b)
{
    if ((a->IsEmpty() && a->IsContained(b)) || (b->IsEmpty() && b->IsContained(a))) {
        mLeft = mRight = mBottom = mTop = 0;
        return 0;
    }
    int result = 0;
    const IRect *upper;
    const IRect *lower;
    if (a->mTop < b->mTop) {
        upper = a;
        lower = b;
    } else {
        upper = b;
        lower = a;
    }
    const IRect *left;
    const IRect *right;
    if (a->mLeft < b->mLeft) {
        left = a;
        right = b;
    } else {
        left = b;
        right = a;
    }
    if (upper->mBottom <= lower->mTop || left->mRight <= right->mLeft) {
        mLeft = mRight = mBottom = mTop = 0;
    } else {
        result = 1;
        mLeft = right->mLeft;
        mTop = lower->mTop;
        mRight = left->mRight < right->mRight ? left->mRight : right->mRight;
        mBottom = upper->mBottom < lower->mBottom ? upper->mBottom : lower->mBottom;
    }
    return result;
}
