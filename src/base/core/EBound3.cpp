#include "common/EBound3.h"
#include "common/EBoundSphere.h"

// The eight corners. Bits 0, 1 and 2 of the index pick the maximum on x, y and z.
void EBound3::GetCorners(EVec3 *corners) const
{
    for (int i = 0; i < 8; i++)
        corners[i].Set(i & 1 ? mMax.x : mMin.x, i & 2 ? mMax.y : mMin.y, i & 4 ? mMax.z : mMin.z);
}

// Grows the box to take in each point.
void EBound3::Add(EVec3 *points, int count)
{
    for (int i = 0; i < count; i++) {
        f32 *from = &points[i].x;
        f32 *bound = &mMin.x;
        for (int axis = 2; axis >= 0; axis--) {
            if (*from < bound[0])
                bound[0] = *from;
            else if (*from > bound[3])
                bound[3] = *from;
            bound++;
            from++;
        }
    }
}

void EBound3::Compute(const EVec3 &center, f32 radius)
{
    mMin.Set(center.x - radius, center.y - radius, center.z - radius);
    mMax.Set(center.x + radius, center.y + radius, center.z + radius);
}

void EBound3::Compute(const EBoundSphere &sphere)
{
    mMin.Set(sphere.mCenter.x - sphere.mRadius, sphere.mCenter.y - sphere.mRadius,
             sphere.mCenter.z - sphere.mRadius);
    mMax.Set(sphere.mCenter.x + sphere.mRadius, sphere.mCenter.y + sphere.mRadius,
             sphere.mCenter.z + sphere.mRadius);
}
