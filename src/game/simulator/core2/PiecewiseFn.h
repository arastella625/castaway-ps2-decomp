#ifndef GAME_SIMULATOR_CORE2_PIECEWISEFN_H
#define GAME_SIMULATOR_CORE2_PIECEWISEFN_H

#include "common/types.h"

// Wii: PiecewisePt, one point of a piecewise linear function.
struct PiecewisePt {
    f32 mX; // 0x00
    f32 mY; // 0x04
};

// Wii: PiecewiseFn, a piecewise linear function: its points and, between each pair, a
// reciprocal for the slope (Wii UpdateReciprocals). Only SetMaxPoints is matched so far.
class PiecewiseFn {
public:
    PiecewiseFn();                             // 0x1DDC18
    ~PiecewiseFn();                            // 0x1DDC30
    void Reset();                              // 0x1DDC78
    void AddPoint(const PiecewisePt &point);   // 0x1B19C8
    void AddPointsFromText(const char *text);  // 0x1B1B20

    PiecewisePt *mPoints; // 0x00
    f32 *mReciprocals;    // 0x04  one fewer than the points
    int mNumPoints;       // 0x08
    int mMaxPoints;       // 0x0c

    // Frees both arrays and makes room for this many points; none for 0 or less.
    void SetMaxPoints(int maxPoints); // 0x1DDC80
};

#endif
