#include "engine/graphics/BSplineVolume.h"

// The cell goes in the bytes of `cell`: x at the top, then y, and z at the bottom. The result is the
// place inside it.
EVec3 BSplineVolume::ParameterizeVert(EVec3 point, int &cell)
{
    EVec3 parameter;
    parameter.x = (point.x - mMin.x) * mScale.x;
    parameter.y = (point.y - mMin.y) * mScale.y;
    parameter.z = (point.z - mMin.z) * mScale.z;
    if (parameter.x > 1.0f)
        parameter.x = 1.0f;
    if (parameter.x < 0.0f)
        parameter.x = 0.0f;
    if (parameter.y > 1.0f)
        parameter.y = 1.0f;
    if (parameter.y < 0.0f)
        parameter.y = 0.0f;
    if (parameter.z > 1.0f)
        parameter.z = 1.0f;
    if (parameter.z < 0.0f)
        parameter.z = 0.0f;
    parameter.x *= mNumX - 3;
    parameter.y *= mNumY - 3;
    parameter.z *= mNumZ - 3;
    int x = (int)parameter.x;
    int y = (int)parameter.y;
    int z = (int)parameter.z;
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (z < 0)
        z = 0;
    if (x > mNumX - 4)
        x = mNumX - 4;
    if (y > mNumY - 4)
        y = mNumY - 4;
    if (z > mNumZ - 4)
        z = mNumZ - 4;
    cell = x << 24 | y << 16 | z;
    parameter.x -= x;
    parameter.y -= y;
    parameter.z -= z;
    return parameter;
}
