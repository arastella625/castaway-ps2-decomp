#include "base/core/ENLattice.h"
#include "base/core/EStream.h"
#include "common/EString.h"
#include "common/EVec3Length.h"
#include "common/EVecMath.h"
#include "common/StringFunctions.h"

extern "C" f32 powf(f32 x, f32 y); // 0x35DD48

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

// Version 0 only. The digits after the name's last "_" replace the number read.
void ENLattice::Read(EStream &stream)
{
    int version;
    stream.Read(&version, 4);
    if (version != 0)
        return;
    stream.Read(mName, 0x80);
    stream.Read(&mNumber, 4);
    stream.Read(&mNumX, 4);
    stream.Read(&mNumY, 4);
    stream.Read(&mNumZ, 4);
    stream.Read(&mCount, 4);
    mPoints.SetSize(mCount, 0);
    for (int i = 0; i < mCount; i++) {
        ENLatticePoints &points = mPoints[i];
        points.mPoints.SetSize(mNumX * mNumY * mNumZ, 0);
        for (int j = 0; j < mNumX * mNumY * mNumZ; j++)
            stream >> points.mPoints[j];
    }
    EString name(mName);
    const char *digits = 0;
    TArray<EString, TArrayDefaultAllocator> tokens;
    name.Tokenize("_", tokens);
    if (tokens.GetCount() > 0)
        digits = tokens[tokens.GetCount() - 1].data;
    if (digits) {
        mNumber = 0;
        int place = 0;
        for (int i = strlen(digits) - 1; i >= 0; i--) {
            mNumber += (int)((digits[i] - '0') * powf(10.0f, place));
            place++;
        }
    }
    ProcessControlPoints();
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

// In place, so that a temporary needs no name.
static inline const EVec3 &Normalized(const EVec3 &v)
{
    Normalize((EVec3 &)v);
    return v;
}

// How far the line b goes on past the end, turned by the angle between a and b once more.
EVec3 ENLattice::ExtendStep(EVec3 a, EVec3 b)
{
    Normalize(a);
    EVec3 side = Cross(Normalized(Cross(a, b)), a);
    f32 along = Dot(b, a);
    f32 across = Dot(b, side);
    return along * a - across * side;
}
