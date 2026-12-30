#ifndef BASE_CORE_EVEC3DECOMP_H
#define BASE_CORE_EVEC3DECOMP_H

#include "common/EVec3.h"

class EBitArray;

// Wii: EVec3Keyframe, one point unpacked. Names ours.
struct EVec3Keyframe {
    EVec3 mPoint;    // 0x00
    int mFrame;      // 0x0C
    f32 field_0x10;  // 0x10
    bool mFlag;      // 0x14
};

// Wii: EVec3Decomp, a compressed position track of an animation. Each point is a bit that says
// something about it (our reading: GetVPoint returns it apart) and then the packed vector.
class EVec3Decomp {
public:
    EBitArray *mBits;   // 0x00
    int mStart;         // 0x04  bits before the track
    int mSegment;       // 0x08  between keyframes mSegment and mSegment + 1
    int mSegmentStart;  // 0x0C  its first frame
    int mSegmentEnd;    // 0x10  and its last
    int mNumFrames;     // 0x14
    int mNumKeys;       // 0x18
    s16 mPointBits;     // 0x1C  bits per point
    s8 mLengthBits;     // 0x1E  of those, the ones for the frames since the point before, less one
    s8 mValueBits;      // 0x1F  of one component: 32 for a plain float, or a fraction of mScale
    s8 field_0x20;      // 0x20  more bits before the point's flag
    u8 field_0x21[0x3];
    f32 field_0x24;     // 0x24  the scale of EVec3Keyframe's 0x10
    f32 mTime;          // 0x28  the frame asked for last
    EVec3 mPoint0;      // 0x2C
    bool mFlag0;        // 0x38
    EVec3 mV0;          // 0x3C
    EVec3 mV1;          // 0x48
    EVec3 mPoint1;      // 0x54
    bool mFlag1;        // 0x60
    f32 mScale[3];      // 0x64
    f32 mBase[3];       // 0x70

    EVec3Decomp() { mBits = 0; }
    void Init(EBitArray *bits, int start); // 0x3D2718
    EVec3 GetFrame(f32 frame);             // 0x3D2C30

    void *operator new(unsigned int size); // 0x3DF5A8
    void operator delete(void *block);     // 0x3DF5E0

    void NextSegment(f32 time);                           // 0x3D2FF0
    void LastSegment(f32 time);                           // 0x3D3168
    void Reset();                                         // 0x3D32D8
    void ResetEnd();                                      // 0x3D33D0
    void ReadAllVs();                                     // 0x3DF618
    void GetVPoint(int index, EVec3 &point, bool &flag);  // 0x3DF698
    void GetV(int which, int index, EVec3 &v);            // 0x3D3AF8
    void GetVecVal(int bit, EVec3 &v);                    // 0x3D3948
    void GetKeyframe(int index, EVec3Keyframe &key);      // 0x3D34E8
};

#endif
