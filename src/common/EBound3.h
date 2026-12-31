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
    // Wii: __ct__7EBound3FRC5EVec3RC5EVec3.
    EBound3(const EVec3 &min, const EVec3 &max)
    {
        mMin = min;
        mMax = max;
    }
    // Both corners at one value; inlined in ERModel's constructor. Name and argument ours.
    explicit EBound3(f32 v) { mMin = mMax = EVec3(v); }

    // Wii: EVec3's operator[]. Name ours.
    static f32 &At(EVec3 &v, int i) { return (&v.x)[i]; }
    static const f32 &At(const EVec3 &v, int i) { return (&v.x)[i]; }

    // Wii: functions; inlined on PS2 (ERLevel::Draw).
    f32 Width() const { return At(mMax, 0) - At(mMin, 0); }
    f32 Height() const { return At(mMax, 1) - At(mMin, 1); }
    f32 Depth() const { return At(mMax, 2) - At(mMin, 2); }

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
    // Wii: Overlap, inlined on PS2 (ObjectManipulator::UpdateObjectHighlights). Touching counts.
    int Overlap(const EBound3 &other) const
    {
        return mMin.x <= other.mMax.x && mMax.x >= other.mMin.x && mMin.y <= other.mMax.y && mMax.y >= other.mMin.y
            && mMin.z <= other.mMax.z && mMax.z >= other.mMin.z;
    }
    EBound3 &operator=(const EBound3 &other)
    {
        mMin = other.mMin;
        mMax = other.mMax;
        return *this;
    }


    // Wii's operators and IsWithin; inlined on PS2 (game/level/ERLevel.cpp).
    bool operator!=(const EBound3 &other) const { return mMin != other.mMin || mMax != other.mMax; }
    bool IsWithin(const EBound3 &other) const
    {
        return At(mMin, 0) >= At(other.mMin, 0) && At(mMax, 0) <= At(other.mMax, 0) &&
               At(mMin, 1) >= At(other.mMin, 1) && At(mMax, 1) <= At(other.mMax, 1) &&
               At(mMin, 2) >= At(other.mMin, 2) && At(mMax, 2) <= At(other.mMax, 2);
    }
    EBound3 &operator+=(const EBound3 &other)
    {
        for (int i = 0; i < 3; ++i) {
            At(mMin, i) = At(mMin, i) < At(other.mMin, i) ? At(mMin, i) : At(other.mMin, i);
            At(mMax, i) = At(other.mMax, i) < At(mMax, i) ? At(mMax, i) : At(other.mMax, i);
        }
        return *this;
    }
    // Wii's, inlined on PS2 (ERoom::CalRoofOpaque): the box of one point, and growing it to take
    // in another.
    EBound3 &operator=(const EVec3 &point)
    {
        mMin = mMax = point;
        return *this;
    }
    EBound3 &operator+=(const EVec3 &point)
    {
        for (int i = 0; i < 3; ++i) {
            f32 value = At(point, i);
            if (value < At(mMin, i))
                At(mMin, i) = value;
            else if (value > At(mMax, i))
                At(mMax, i) = value;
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
