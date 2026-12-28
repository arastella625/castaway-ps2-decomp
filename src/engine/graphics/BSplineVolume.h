#ifndef ENGINE_GRAPHICS_BSPLINEVOLUME_H
#define ENGINE_GRAPHICS_BSPLINEVOLUME_H

#pragma interface

#include "common/EVec3.h"
#include "common/types.h"

class EFile;
class EStream;

// Wii: BSplineVolume, a lattice that bends the part of a model inside it. The field names are ours.
class BSplineVolume {
public:
    u8 pad_0x0[0x80];
    u8 mBone;         // 0x80  twice the number a strip's colours give (ESubModelShader)
    u8 pad_0x81[0xf];
    int mVolumeCount; // 0x90  the first is the rest shape, the others its keyframes
    void *mVolumes;   // 0x94
    void *mBlended;   // 0x98
    bool mDeltas;     // 0x9C  the keyframes hold differences from the rest shape (0x43B7C8)
    bool mDirty;      // 0xA0
    f32 *mWeights;    // 0xA4
    u8 pad_0xa8[0x34];
    // vptr 0xDC

    virtual ~BSplineVolume();
    virtual void Read(EStream &stream);
    virtual void Read(EFile *file);

    void BlendVolumes(); // 0x43B978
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
