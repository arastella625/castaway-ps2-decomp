#include "engine/graphics/BSplineVolume.h"

// The box around the rest shape's inner points; the outer layer only steers the curves.
void BSplineVolume::ParameterizeControlPoints()
{
    bool first = true;
    for (int x = 1; x < mNumX - 1; x++) {
        for (int y = 1; y < mNumY - 1; y++) {
            for (int z = 1; z < mNumZ - 1; z++) {
                if (first) {
                    first = false;
                    mMin.x = mVolumes[0][x][y][z].x * (1.0f / 4096.0f);
                    mMin.y = mVolumes[0][x][y][z].y * (1.0f / 4096.0f);
                    mMin.z = mVolumes[0][x][y][z].z * (1.0f / 4096.0f);
                    mMax.x = mVolumes[0][x][y][z].x * (1.0f / 4096.0f);
                    mMax.y = mVolumes[0][x][y][z].y * (1.0f / 4096.0f);
                    mMax.z = mVolumes[0][x][y][z].z * (1.0f / 4096.0f);
                } else {
                    if (mVolumes[0][x][y][z].x * (1.0f / 4096.0f) < mMin.x)
                        mMin.x = mVolumes[0][x][y][z].x * (1.0f / 4096.0f);
                    if (mVolumes[0][x][y][z].y * (1.0f / 4096.0f) < mMin.y)
                        mMin.y = mVolumes[0][x][y][z].y * (1.0f / 4096.0f);
                    if (mVolumes[0][x][y][z].z * (1.0f / 4096.0f) < mMin.z)
                        mMin.z = mVolumes[0][x][y][z].z * (1.0f / 4096.0f);
                    if (mVolumes[0][x][y][z].x * (1.0f / 4096.0f) > mMax.x)
                        mMax.x = mVolumes[0][x][y][z].x * (1.0f / 4096.0f);
                    if (mVolumes[0][x][y][z].y * (1.0f / 4096.0f) > mMax.y)
                        mMax.y = mVolumes[0][x][y][z].y * (1.0f / 4096.0f);
                    if (mVolumes[0][x][y][z].z * (1.0f / 4096.0f) > mMax.z)
                        mMax.z = mVolumes[0][x][y][z].z * (1.0f / 4096.0f);
                }
            }
        }
    }
    mScale.x = 1.0f / (mMax.x - mMin.x);
    mScale.y = 1.0f / (mMax.y - mMin.y);
    mScale.z = 1.0f / (mMax.z - mMin.z);
}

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

void BSplineVolume::GenerateControlPointDeltas()
{
    if (!mDeltas) {
        for (int x = 0; x < mNumX; x++) {
            for (int y = 0; y < mNumY; y++) {
                for (int z = 0; z < mNumZ; z++) {
                    for (int i = 1; i < mVolumeCount; i++) {
                        mVolumes[i][x][y][z].x -= mVolumes[0][x][y][z].x;
                        mVolumes[i][x][y][z].y -= mVolumes[0][x][y][z].y;
                        mVolumes[i][x][y][z].z -= mVolumes[0][x][y][z].z;
                    }
                }
            }
        }
        mDeltas = true;
    }
}

// Adds each keyframe's differences to the rest shape by its weight.
void BSplineVolume::BlendVolumes()
{
    if (mBlended && mDirty) {
        for (int x = 0; x < mNumX; x++) {
            for (int y = 0; y < mNumY; y++) {
                for (int z = 0; z < mNumZ; z++) {
                    mBlended[x][y][z] = mVolumes[0][x][y][z];
                    for (int i = 1; i < mVolumeCount; i++) {
                        if (mWeights[i - 1] != 0.0f) {
                            EVec3 point = mBlended[x][y][z].ToVec();
                            EVec3 delta = mVolumes[i][x][y][z].ToVec();
                            point += delta * mWeights[i - 1];
                            mBlended[x][y][z].x = (s16)(int)(point.x * 4096.0f);
                            mBlended[x][y][z].y = (s16)(int)(point.y * 4096.0f);
                            mBlended[x][y][z].z = (s16)(int)(point.z * 4096.0f);
                        }
                    }
                }
            }
        }
        mDirty = false;
    }
}

EVec3 BSplineVolume::Interpolate(const EVec3 *points, f32 t, f32 a, f32 b, f32 c, f32 d)
{
    f32 square = t * t;
    f32 cube = square * t;
    f32 basis[4];
    basis[0] = 2.0f * cube - 3.0f * square + 1.0f;
    basis[1] = -(2.0f * cube - 3.0f * square);
    basis[2] = t - 2.0f * square + cube;
    basis[3] = cube - square;
    EVec3 result;
    f32 weights[4];
    weights[0] = -basis[2] * b;
    weights[1] = basis[0] + basis[2] * d - basis[3] * a;
    weights[2] = basis[1] + basis[2] * a + basis[3] * c;
    weights[3] = basis[3] * b;
    result = points[0] * weights[0] + points[1] * weights[1] + points[2] * weights[2] + points[3] * weights[3];
    return result;
}

// Along z for sixteen curves, then y for four, then x.
EVec3 BSplineVolume::GetPosition(EVec3 *parameter, int cell) const
{
    EVec3 result(0.0f, 0.0f, 0.0f);
    if (!mBlended)
        return result;
    EVec3 place(*parameter);
    EVec3 planes[4][4];
    int x = (cell >> 24) & 0xFF;
    int y = (cell >> 16) & 0xFF;
    int z = cell & 0xFF;
    EVec3 row[4];
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            for (int k = 0; k < 4; k++)
                row[k] = mBlended[i + x][j + y][k + z].ToVec();
            planes[i][j] = Interpolate(row, place.z, field_0xcc, field_0xd0, field_0xd4, field_0xd8);
        }
    }
    for (int i = 0; i < 4; i++)
        row[i] = Interpolate(planes[i], place.y, field_0xcc, field_0xd0, field_0xd4, field_0xd8);
    result = Interpolate(row, place.x, field_0xcc, field_0xd0, field_0xd4, field_0xd8);
    return result;
}
