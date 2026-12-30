#include "common/EBound3.h"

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
