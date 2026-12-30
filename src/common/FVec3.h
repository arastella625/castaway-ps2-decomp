#ifndef COMMON_FVEC3_H
#define COMMON_FVEC3_H

#include "common/types.h"
#include "common/EVec3.h"

// Wii: FVec3, a vector of packed floats. FVec3<unsigned short> is the colour an animation gives a
// light: 16 bits each, without the exponent's top bits and the mantissa's lower half.
template <class T> struct FVec3 {
    T x, y, z;

    EVec3 GetEVec3(); // 0x351028 for unsigned short
};

#endif
