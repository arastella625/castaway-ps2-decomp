#ifndef ENGINE_GRAPHICS_BSPLINEVOLUME_H
#define ENGINE_GRAPHICS_BSPLINEVOLUME_H

#pragma interface

#include "common/eastl.h"
#include "common/EVec3.h"
#include "common/types.h"

class EFile;
class EStream;

// A control point as it is stored, 4096 to one. Our name.
struct BSplinePoint {
    s16 x, y, z;

    EVec3 ToVec() const { return EVec3(x * (1.0f / 4096.0f), y * (1.0f / 4096.0f), z * (1.0f / 4096.0f)); }
};

// Wii: BSplineVolume, a lattice that bends the part of a model inside it. The field names are ours.
class BSplineVolume {
public:
    u8 pad_0x0[0x80];
    u8 mBone;         // 0x80  twice the number a strip's colours give (ESubModelShader)
    int mNumX;        // 0x84  control points along each axis
    int mNumY;        // 0x88
    int mNumZ;        // 0x8C
    int mVolumeCount; // 0x90  the first is the rest shape, the others its keyframes
    BSplinePoint ****mVolumes; // 0x94  each by x, then y, then z
    BSplinePoint ***mBlended;  // 0x98
    bool mDeltas;     // 0x9C  the keyframes hold differences from the rest shape (GenerateControlPointDeltas)
    bool mDirty;      // 0xA0
    f32 *mWeights;    // 0xA4
    EVec3 mMin;       // 0xA8  the corner parameters count from
    EVec3 mMax;       // 0xB4
    EVec3 mScale;     // 0xC0  turns a distance from it into 0 to 1
    // How the slope at a point follows from its neighbours: the next and the one before it, at the
    // start of a cell (field_0xd8, field_0xd0) and at its end. The guess fits the arithmetic only.
    f32 field_0xcc;   // 0xCC
    f32 field_0xd0;   // 0xD0
    f32 field_0xd4;   // 0xD4
    f32 field_0xd8;   // 0xD8
    // vptr 0xDC

    // Clears everything up to the point arrays in one go; no out-of-line copy.
    BSplineVolume() : mDeltas(false), mDirty(true)
    {
        memset(this, 0, 0x94);
        mWeights = 0;
        mVolumes = 0;
        mBlended = 0;
        field_0xcc = 0.0f;
        field_0xd0 = 1.0f;
        field_0xd4 = -1.0f;
        field_0xd8 = 1.0f;
    }
    virtual ~BSplineVolume();
    virtual void Read(EStream &stream);
    virtual void Read(EFile *file);

    void ParameterizeControlPoints();  // 0x43B1E0  Wii's name
    void GenerateControlPointDeltas(); // 0x43B7C8
    void BlendVolumes(); // 0x43B978
    // The curve through the middle two of four points, t of the way along. Our name.
    static EVec3 Interpolate(const EVec3 *points, f32 t, f32 a, f32 b, f32 c, f32 d); // 0x43BC68
    // A point's place in the volume, and back. `cell` is ours.
    EVec3 ParameterizeVert(EVec3 point, int &cell);         // 0x43B5E0
    EVec3 GetPosition(EVec3 *parameter, int cell) const; // 0x43BE18

    // Our names; inlined in ERModel.
    bool SetWeight(int keyframe, f32 weight)
    {
        if (mWeights[keyframe] != weight) {
            mWeights[keyframe] = weight;
            mDirty = true;
            return true;
        }
        return mDirty;
    }
    int GetNumKeyframes() const
    {
        if (!mVolumes || mVolumeCount < 2)
            return 0;
        return mVolumeCount - 1;
    }
};

#endif
