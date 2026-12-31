#ifndef GAME_SIMULATOR_CORE2_PIECEWISEFN_H
#define GAME_SIMULATOR_CORE2_PIECEWISEFN_H

#include "common/types.h"

// Wii: PiecewisePt, one point of a piecewise linear function.
struct PiecewisePt {
    f32 mX; // 0x00
    f32 mY; // 0x04
};

// Wii: PiecewiseFn, a piecewise linear function: its points and, between each pair, a
// reciprocal for the slope (Wii UpdateReciprocals).
class PiecewiseFn {
public:
    PiecewiseFn();                             // 0x1DDC18
    ~PiecewiseFn();                            // 0x1DDC30
    void Reset();                              // 0x1DDC78
    void AddPoint(const PiecewisePt &point);   // 0x1B19C8
    void AddPointsFromText(const char *text);  // 0x1B1B20
    // Wii's names; both inlined on PS2. Past either end the value is the end point's.
    f32 GetValue(f32 x) const
    {
        if (mNumPoints == 0)
            return 0.0f;
        f32 delta = 0.0f;
        int i;
        for (i = mNumPoints - 1; i >= 0; i--) {
            delta = x - mPoints[i].mX;
            if (delta > 0.0f)
                break;
        }
        if (i == mNumPoints - 1)
            return mPoints[i].mY;
        if (i == -1)
            return mPoints[0].mY;
        delta *= mReciprocals[i];
        delta *= mPoints[i + 1].mY - mPoints[i].mY;
        return delta + mPoints[i].mY;
    }
    void UpdateReciprocals()
    {
        for (int i = 0; i < mNumPoints - 1; i++)
            mReciprocals[i] = 1.0f / (mPoints[i + 1].mX - mPoints[i].mX);
    }

    PiecewisePt *mPoints; // 0x00
    f32 *mReciprocals;    // 0x04  one fewer than the points
    int mNumPoints;       // 0x08
    int mMaxPoints;       // 0x0c

    // Frees both arrays and makes room for this many points; none for 0 or less.
    void SetMaxPoints(int maxPoints); // 0x1DDC80
};

#endif
