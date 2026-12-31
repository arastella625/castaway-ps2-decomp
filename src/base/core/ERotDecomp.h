#ifndef BASE_CORE_EROTDECOMP_H
#define BASE_CORE_EROTDECOMP_H

#include "base/core/EQuat.h"

class EBitArray;

// Wii: ERotKeyframe, 0x1C bytes.
struct ERotKeyframe {
    EQuat mRotation;      // 0x00
    int mFrame;           // 0x10  name ours
    f32 field_0x14;       // 0x14
    bool mFlag;           // 0x18  goes to ERotDecomp's mFlag0 or mFlag1. Name ours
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

    // As in EVec3Decomp; the names are ours.
    EQuat mPoint0;            // 0x000
    EQuat mQ0;                // 0x010
    EQuat mQ1;                // 0x020
    EQuat mPoint1;            // 0x030
    EBitArray *mBits;         // 0x040
    int mStart;               // 0x044  bits before the track
    int mSegmentStart;        // 0x048
    int mSegmentEnd;          // 0x04C
    int mNumFrames;           // 0x050
    int mSegment;             // 0x054
    int mNumKeys;             // 0x058
    s16 mPointBits;           // 0x05C  bits per point
    s8 mLengthBits;           // 0x05E
    s8 mValueBits;            // 0x05F  of x, y and z each: 32 for a plain float, or a signed fraction
    s8 field_0x60;            // 0x060  more bits before the point's flag
    u8 field_0x61[0x3];
    f32 mValueScale;          // 0x064
    f32 field_0x68;           // 0x068  the scale of ERotKeyframe's 0x14
    f32 mTime;                // 0x06C
    bool mFlag0;              // 0x070
    bool mFlag1;              // 0x074
    u8 field_0x78[0x1c];
    int field_0x94;           // 0x094  -1 after Reset
    CachedKeyframe mCache[4]; // 0x098
    int mCacheIndex;          // 0x118  the newest
    u8 field_0x11c[4];

    ERotDecomp() { mBits = 0; }
    void Init(EBitArray *bits, int start); // 0x3CC548
    EQuat GetFrame(f32 frame);             // 0x3CC938

    void NextSegment(f32 time);                               // 0x3CCD18
    void LastSegment(f32 time);                               // 0x3CCF88
    void Reset();                                             // 0x3CD1F0
    void ResetEnd();                                          // 0x3CD320
    void ReadAllQs();                                         // 0x3CD438
    void GetQuatVal(int bit, EQuat &q);                       // 0x3CDB70
    void GetQ(int which, int index, EQuat &q);                // 0x3CE348
    void GetKeyframe(int index, ERotKeyframe &key);           // 0x3CD698
    EQuat GetPoint(int index, bool &flag);                    // inlined; name ours

    void *operator new(unsigned int size); // 0x3DDC98  from a pool of its own
    void operator delete(void *block);     // 0x3DDD40

    ERotKeyframe *GetCachedKeyFrame(int frame);               // 0x3DDE00
    void CacheKeyFrame(const ERotKeyframe &key, int frame);   // 0x3DDE40
};

// Wii: ERotDecomp1DofKeyframe. Names ours.
struct ERotDecomp1DofKeyframe {
    f32 mAngle;     // 0x0
    int mFrame;     // 0x4
    f32 field_0x8;  // 0x8
};

// Wii: ERotDecomp1Dof, the same for a joint that turns about one axis.
class ERotDecomp1Dof {
public:
    // As in EVec3Decomp; the names are ours.
    EBitArray *mBits;  // 0x00
    int mStart;        // 0x04  bits before the track
    int mSegmentStart; // 0x08
    int mSegmentEnd;   // 0x0C
    int mNumFrames;    // 0x10
    int mSegment;      // 0x14
    int mNumKeys;      // 0x18
    s16 mPointBits;    // 0x1C  bits per point
    s8 mLengthBits;    // 0x1E
    s8 mAngleBits;     // 0x1F  32 for a plain float, or a fraction of mAngleScale
    s8 field_0x20;     // 0x20  more bits before the point's angle
    f32 mAngleScale;   // 0x24
    f32 mAngleBase;    // 0x28
    f32 field_0x2c;    // 0x2C  the scale of ERotDecomp1DofKeyframe's 0x8
    f32 mTime;         // 0x30
    f32 mAngle0;       // 0x34
    f32 mV0;           // 0x38
    f32 mV1;           // 0x3C
    f32 mAngle1;       // 0x40
    EVec3 mAxis;       // 0x44

    ERotDecomp1Dof() { mBits = 0; }
    void Init(EBitArray *bits, int start); // 0x3CE7E0
    EQuat GetFrame(f32 frame);             // 0x3CEE68
    void NextSegment(f32 time);            // 0x3CF478
    void LastSegment(f32 time);            // 0x3CF758
    void Reset();                          // 0x3CFA38
    void ResetEnd();                       // 0x3CFB30
    void ReadAllAngles();                  // 0x3CFC48
    f32 GetAngle(int which, int index);    // 0x3D0518
    void GetKeyframe(int index, ERotDecomp1DofKeyframe &key); // 0x3CFFD0
    f32 ReadAngle(int bit) const;          // inlined; name ours
    f32 GetPoint(int index) const; // inlined; name ours

    void *operator new(unsigned int size); // 0x3DDEF8
    void operator delete(void *block);     // 0x3DDF30
};

#endif
