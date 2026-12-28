#ifndef ENGINE_GRAPHICS_EACTRACKSTREAMS_H
#define ENGINE_GRAPHICS_EACTRACKSTREAMS_H

#include "base/core/TArray.h"

class ERotDecomp;
class ERotDecomp1Dof;
class EVec3Decomp;
class EVisInfoDecomp;
class ScalarDecomp;

// The decompressors a track runs for one node, null where the clip stores a constant instead.
// Name ours. Each one's place in the clip is the EAnimNodeDataPos field named beside it.
struct EACTrackNodeStreams {
    ERotDecomp *mRotation;         // 0x00  mRotation
    ERotDecomp1Dof *mRotation1Dof; // 0x04  mRotation, when the bit there is set
    EVec3Decomp *field_0x8;        // 0x08  field_0xc
    EVec3Decomp *field_0xc;        // 0x0c  field_0x8
    EVisInfoDecomp *mVisible;      // 0x10
    EVec3Decomp *field_0x14;       // 0x14
    ScalarDecomp *field_0x18;      // 0x18
    ScalarDecomp *field_0x1c;      // 0x1c
    ScalarDecomp *field_0x20;      // 0x20
};

// Wii: EACTrackMorphWeightChannelStreams, the same for one morph channel.
struct EACTrackMorphWeightChannelStreams {
    ScalarDecomp *mWeight; // 0x0
};

typedef TArray<EACTrackMorphWeightChannelStreams, TArrayDefaultAllocator> EACTrackMorphStreams;
// Out of line, in base/core/TArray.cpp.
template <> void TArray<EACTrackMorphWeightChannelStreams, TArrayDefaultAllocator>::Deallocate(); // 0x40C1E0

#endif
