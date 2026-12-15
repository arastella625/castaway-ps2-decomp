#ifndef COMMON_EBOUND3_H
#define COMMON_EBOUND3_H

#include "common/types.h"
#include "common/EVec3.h"

// Wii: EBound3, a box.
struct EBound3 {
    EVec3 mMin; // 0x00
    EVec3 mMax; // 0x0c

    // Wii: EVec3's + operator. The box's maximum reaches it by reference. Above Center, or GCC
    // leaves it out of line.
    static EVec3 Add(const EVec3 &a, const EVec3 &b)
    {
        return EVec3(a.x + b.x, a.y + b.y, a.z + b.z);
    }

    // Wii: Center, inlined on PS2 (ObjectManipulator::UpdateOverlapIntersection).
    EVec3 Center() const
    {
        EVec3 sum = Add(mMin, mMax);
        return EVec3(sum.x * 0.5f, sum.y * 0.5f, sum.z * 0.5f);
    }
    // The box that holds the other one's eight corners after the matrix. Name ours.
    void Transform(const EBound3 &box, const EMat4 &mat); // 0x3C5930
    EBound3 &operator=(const EBound3 &other)
    {
        mMin = other.mMin;
        mMax = other.mMax;
        return *this;
    }
};

#endif
