#ifndef COMMON_EQUAT_H
#define COMMON_EQUAT_H

#include "common/types.h"
#include "common/EVec3.h"

// Wii: EQuat. Out of line on PS2 too.
struct EQuat {
    f32 x, y, z, w;

    void SetEuler(f32 a, f32 b, f32 c); // 0x3DD348  radians
    void ToMat4(EMat4 &mat) const;      // 0x3DD280
};

#endif
