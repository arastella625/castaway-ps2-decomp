#ifndef BASE_CORE_EROTDECOMP_H
#define BASE_CORE_EROTDECOMP_H

#include "base/core/EQuat.h"

class EBitArray;

// Wii: ERotKeyframe, 0x1C bytes. Only the rotation's place is proven, by its size.
struct ERotKeyframe {
    EQuat mRotation;      // 0x00
    u32 field_0x10[3];    // 0x10
};

// Wii: ERotDecomp, a compressed rotation track of an animation. The last four keyframes unpacked
// are kept, the oldest replaced first.
class ERotDecomp {
public:
    struct CachedKeyframe {
        ERotKeyframe key; // 0x00
        int frame;        // 0x1C

        CachedKeyframe() : frame(-1) {}
    };

    u8 field_0x0[0x40];
    u32 field_0x40;           // 0x040  the constructor clears it
    u8 field_0x44[0x54];
    CachedKeyframe mCache[4]; // 0x098
    int mCacheIndex;          // 0x118  the newest
    u8 field_0x11c[4];

    ERotDecomp() { field_0x40 = 0; }
    void Init(EBitArray *bits, int start); // 0x3CC548
    EQuat GetFrame(f32 frame);             // 0x3CC938

    void *operator new(unsigned int size); // 0x3DDC98  from a pool of its own
    void operator delete(void *block);     // 0x3DDD40

    ERotKeyframe *GetCachedKeyFrame(int frame);               // 0x3DDE00
    void CacheKeyFrame(const ERotKeyframe &key, int frame);   // 0x3DDE40
};

// Wii: ERotDecomp1Dof, the same for a joint that turns about one axis.
class ERotDecomp1Dof {
public:
    EBitArray *mBits; // 0x00
    u8 field_0x4[0x4c];

    ERotDecomp1Dof() { mBits = 0; }
    void Init(EBitArray *bits, int start); // 0x3CE7E0
    EQuat GetFrame(f32 frame);             // 0x3CEE68
    void *operator new(unsigned int size); // 0x3DDEF8
    void operator delete(void *block);     // 0x3DDF30
};

#endif
