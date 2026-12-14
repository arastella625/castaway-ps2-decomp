#include "game/simulator/core2/PiecewiseFn.h"

void PiecewiseFn::SetMaxPoints(int maxPoints)
{
    if (mPoints)
        delete[] mPoints;
    mPoints = 0;
    if (mReciprocals)
        delete[] mReciprocals;
    mReciprocals = 0;
    mNumPoints = 0;
    mMaxPoints = maxPoints;
    if (maxPoints > 0) {
        mPoints = new PiecewisePt[maxPoints];
        mReciprocals = new f32[mMaxPoints - 1];
    } else {
        mMaxPoints = 0;
    }
}
