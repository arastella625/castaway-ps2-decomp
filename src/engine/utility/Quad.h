#ifndef ENGINE_UTILITY_QUAD_H
#define ENGINE_UTILITY_QUAD_H

#include "common/EVec3.h"

// Wii: Quad, four corners on the ground in order. Only x and y decide what is inside.
class Quad {
public:
    EVec3 mCorners[4]; // 0x00

    // Wii's names. PinToQuad moves a point outside an edge onto it and returns whether it did.
    bool IsInQuad(const EVec3 *point) const; // 0x45E048
    bool PinToQuad(EVec3 *point) const;      // 0x45E180
};

#endif
