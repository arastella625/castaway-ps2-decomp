#include "common/EBound3.h"
#include "common/EBoundSphere.h"
#include "common/EVec3Length.h"

// EBound3::operator+=, but reading each bound afresh. Name ours.
static inline void Stretch(EBound3 &box, const EVec3 &point)
{
    for (int i = 0; i < 3; i++) {
        f32 value = (&point.x)[i];
        if (value < (&box.mMin.x)[i])
            (&box.mMin.x)[i] = value;
        else if (value > (&box.mMax.x)[i])
            (&box.mMax.x)[i] = value;
    }
}

void EBound3::Add(const EVec3 *points, int count, const EMat4 &mat)
{
    for (int i = 0; i < count; i++)
        Stretch(*this, points[i] * mat);
}

// EBound3.cpp has the out-of-line copy.
inline void EBound3::GetCorners(EVec3 *corners) const
{
    for (int i = 0; i < 8; i++)
        corners[i].Set(i & 1 ? mMax.x : mMin.x, i & 2 ? mMax.y : mMin.y, i & 4 ? mMax.z : mMin.z);
}

void EBound3::Transform(const EBound3 &box, const EMat4 &mat)
{
    EVec3 corners[8];
    box.GetCorners(corners);
    mMin = mMax = corners[0] * mat;
    Add(corners + 1, 7, mat);
}

void EBound3::CalcBoundSphere(EBoundSphere &sphere) const
{
    sphere.mCenter = Center();
    sphere.mRadius = Mag(sphere.mCenter - mMax);
}

// The sphere round two others. One that holds the other is kept as it is.
EBoundSphere &EBoundSphere::Combine(const EBoundSphere &a, const EBoundSphere &b)
{
    EVec3 between = b.mCenter - a.mCenter;
    f32 distance = Mag(between);
    if (distance != 0.0f) {
        EVec3 direction = between * (1.0f / distance);
        EVec3 first = a.mCenter - a.mRadius * direction;
        EVec3 second = b.mCenter + b.mRadius * direction;
        mCenter = (first + second) * 0.5f;
        mRadius = Mag(first - mCenter);
        if (mRadius < a.mRadius)
            *this = a;
        else if (mRadius < b.mRadius)
            *this = b;
    } else {
        mCenter = a.mCenter;
        mRadius = b.mRadius >? a.mRadius;
    }
    return *this;
}
