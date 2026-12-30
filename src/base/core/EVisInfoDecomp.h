#ifndef BASE_CORE_EVISINFODECOMP_H
#define BASE_CORE_EVISINFODECOMP_H

#include "common/types.h"

class EBitArray;

// Wii: EVisInfoDecomp, whether something shows in each frame: one bit a frame, from mStart on.
class EVisInfoDecomp {
public:
    EBitArray *mBits; // 0x0
    int mStart;       // 0x4

    EVisInfoDecomp() { mBits = 0; }

    void Init(EBitArray *bits, int start); // 0x3DF738
    bool GetFrame(f32 frame);              // 0x3DF748
};

#endif
