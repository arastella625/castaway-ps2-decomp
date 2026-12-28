#ifndef BASE_CORE_SCALARDECOMP_H
#define BASE_CORE_SCALARDECOMP_H

#include "common/types.h"

class EBitArray;

// Wii: ScalarDecomp, a compressed track of one number. EVec3Decomp's twin without the flags.
class ScalarDecomp {
public:
    EBitArray *mBits; // 0x00
    int mStart;       // 0x04  bits before the track
    int mSegment;     // 0x08
    int mSegmentStart; // 0x0C
    int mSegmentEnd;  // 0x10
    int field_0x14;
    f32 mTime;        // 0x18  the frame asked for last
    f32 mPoint0;      // 0x1C
    f32 mV0;          // 0x20
    f32 mV1;          // 0x24
    f32 mPoint1;      // 0x28
    u8 field_0x2c[0x8];
    s16 mNumFrames;   // 0x34
    s16 mNumKeys;     // 0x36
    s16 mPointBits;   // 0x38  bits per point
    s8 mLengthBits;   // 0x3A  this and 0x3C: bits before the point's value
    s8 field_0x3b;
    s8 field_0x3c;    // 0x3C
    s8 mSkipVs;       // 0x3D  the caller is going too fast to need mV0 and mV1

    ScalarDecomp() { mBits = 0; }
    void Init(EBitArray *bits, int start); // 0x3D3F20
    f32 GetFrame(f32 frame);               // 0x3D4410

    void *operator new(unsigned int size); // 0x3DFB18
    void operator delete(void *block);     // 0x3DFB50

    void NextSegment(f32 time);              // 0x3D4668
    void LastSegment(f32 time);              // 0x3D4808
    void Reset();                            // 0x3D49A8
    void ResetEnd();                         // 0x3D4AA0
    void ReadAllVs();                        // 0x3DFB88
    void GetVPoint(int index, f32 &point);   // 0x3DFC00
    void GetV(int which, int index, f32 &v); // 0x3D5120
    void GetVal(int bit, f32 &value);        // 0x3D4FA0
};

#endif
