#ifndef COMMON_EBOUND3_H
#define COMMON_EBOUND3_H

#include "common/types.h"
#include "common/EVec3.h"

struct EBoundSphere;

// Wii: EBound3, a box.
struct EBound3 {
    EVec3 mMin; // 0x00
    EVec3 mMax; // 0x0c

    EBound3() {}
    EBound3(const EBound3 &other)
    {
        mMin = other.mMin;
        mMax = other.mMax;
    }
    // Both corners at one value; inlined in ERModel's constructor. Name and argument ours.
    explicit EBound3(f32 v) { mMin = mMax = EVec3(v); }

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

    // Wii: __apl__7EBound3FRC5EVec3, the box stretched to hold a point.
    EBound3 &operator+=(const EVec3 &point)
    {
        for (int i = 0; i < 3; i++) {
            f32 value = (&point.x)[i];
            f32 *high = &(&mMax.x)[i];
            f32 *low = &(&mMin.x)[i];
            if (value < *low)
                *low = value;
            else if (value > *high)
                *high = value;
        }
        return *this;
    }

    // base/core
    void CalcBoundSphere(EBoundSphere &sphere) const; // 0x3C5AA0  Wii's name
    void GetCorners(EVec3 *corners) const;         // 0x3D9360
    void Add(EVec3 *points, int count);            // 0x3D93C8
    // The same after the matrix. Name ours.
    void Add(const EVec3 *points, int count, const EMat4 &mat); // 0x3C5800
    void Compute(const EVec3 &center, f32 radius); // 0x3D9448
    void Compute(const EBoundSphere &sphere);      // 0x3D9498
};

#endif
