#include "base/core/ENLattice.h"

// A keyframe's own array is made, copied and freed inside the outer array's loops.
template <> inline TArray<EVec3, TArrayDefaultAllocator>::TArray()
{
    Init();
}
template <> inline TArray<EVec3, TArrayDefaultAllocator>::~TArray()
{
    Deallocate();
}
template <> inline TArray<EVec3, TArrayDefaultAllocator> &
TArray<EVec3, TArrayDefaultAllocator>::operator=(const TArray<EVec3, TArrayDefaultAllocator> &other)
{
    return AssignBody(other);
}

template <> void TArray<ENLatticePoints, TArrayDefaultAllocator>::SetSize(int count, int capacity)
{
    SetSizeBody(count, capacity);
}

void ENLattice::ProcessControlPoints()
{
    int count = (mNumX + 2) * (mNumY + 2) * (mNumZ + 2);
    mProcessed.SetSize(mCount, 0);
    for (int i = 0; i < mCount; i++)
        mProcessed[i].mPoints.SetSize(count, 0);
    for (int i = 0; i < mCount; i++) {
        for (int x = 0; x < mNumX + 2; x++) {
            for (int y = 0; y < mNumY + 2; y++) {
                for (int z = 0; z < mNumZ + 2; z++) {
                    mProcessed[i].mPoints[x * (mNumZ + 2) * (mNumY + 2) + y * (mNumZ + 2) + z] =
                        GetProcessPoint(i, x - 1, y - 1, z - 1);
                }
            }
        }
    }
}

// A point of the lattice, or outside it one that carries on from the points at that end.
EVec3 ENLattice::GetProcessPoint(int frame, int x, int y, int z)
{
    int ox = x;
    int oy = y;
    int oz = z;
    if (x < 0)
        x = 0;
    if (x > mNumX - 1)
        x = mNumX - 1;
    if (y < 0)
        y = 0;
    if (y > mNumY - 1)
        y = mNumY - 1;
    if (z < 0)
        z = 0;
    if (z > mNumZ - 1)
        z = mNumZ - 1;
    EVec3 point(mPoints[frame].mPoints[x * mNumZ * mNumY + y * mNumZ + z]);
    if (ox != x || oy != y || oz != z) {
        EVec3 first(point);
        EVec3 second;
        EVec3 third;
        if (ox < 0) {
            first = GetProcessPoint(frame, x, oy, oz);
            second = GetProcessPoint(frame, x + 1, oy, oz);
            if (mNumX > 2) {
                third = GetProcessPoint(frame, x + 2, oy, oz);
                point += ExtendStep(first - second, second - third);
            } else {
                point += first - second;
            }
        }
        if (ox > mNumX - 1) {
            first = GetProcessPoint(frame, x, oy, oz);
            second = GetProcessPoint(frame, x - 1, oy, oz);
            if (mNumX > 2) {
                third = GetProcessPoint(frame, x - 2, oy, oz);
                point += ExtendStep(first - second, second - third);
            } else {
                point += first - second;
            }
        }
        if (oy < 0) {
            first = GetProcessPoint(frame, ox, y, oz);
            second = GetProcessPoint(frame, ox, y + 1, oz);
            if (mNumY > 2) {
                third = GetProcessPoint(frame, ox, y + 2, oz);
                point += ExtendStep(first - second, second - third);
            } else {
                point += first - second;
            }
        }
        if (oy > mNumY - 1) {
            first = GetProcessPoint(frame, ox, y, oz);
            second = GetProcessPoint(frame, ox, y - 1, oz);
            if (mNumY > 2) {
                third = GetProcessPoint(frame, ox, y - 2, oz);
                point += ExtendStep(first - second, second - third);
            } else {
                point += first - second;
            }
        }
        if (oz < 0) {
            first = GetProcessPoint(frame, ox, oy, z);
            second = GetProcessPoint(frame, ox, oy, z + 1);
            if (mNumZ > 2) {
                third = GetProcessPoint(frame, ox, oy, z + 2);
                point += ExtendStep(first - second, second - third);
            } else {
                point += first - second;
            }
        }
        if (oz > mNumZ - 1) {
            first = GetProcessPoint(frame, ox, oy, z);
            second = GetProcessPoint(frame, ox, oy, z - 1);
            if (mNumZ > 2) {
                third = GetProcessPoint(frame, ox, oy, z - 2);
                point += ExtendStep(first - second, second - third);
            } else {
                point += first - second;
            }
        }
    }
    return point;
}
