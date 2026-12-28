#include "base/core/EBitArray.h"
#include "base/core/EVec3Decomp.h"
#include "base/core/engine/dependencies/EAHeap.h"

void *EVec3Decomp::operator new(unsigned int size)
{
    return MainHeap()->MallocWrapper(size, 0);
}

void EVec3Decomp::operator delete(void *block)
{
    MainHeap()->Free(block);
}

#define FLT_MAX 3.40282347e+38F

// The frames between a point and the one before, less one.
static inline u32 GetLength(const EVec3Decomp *decomp, int point)
{
    return decomp->mBits->GetBits(decomp->mStart + point * decomp->mPointBits, decomp->mLengthBits);
}

void EVec3Decomp::NextSegment(f32 time)
{
    mSegmentStart = mSegmentEnd;
    mSegment++;
    int length = GetLength(this, mSegment + 1);
    int end = mSegmentEnd + 1;
    mSegmentEnd = end + length;
    int next = mSegment + 1;
    GetV(1, mSegment, mV0);
    GetV(0, next, mV1);
    mPoint0 = mPoint1;
    mFlag0 = mFlag1;
    GetVPoint(next, mPoint1, mFlag1);
}

void EVec3Decomp::LastSegment(f32 time)
{
    mSegment--;
    mSegmentEnd = mSegmentStart;
    int length = GetLength(this, mSegment + 1);
    int start = mSegmentStart - 1;
    mSegmentStart = start - length;
    int next = mSegment + 1;
    GetV(1, mSegment, mV0);
    GetV(0, next, mV1);
    mPoint1 = mPoint0;
    mFlag1 = mFlag0;
    GetVPoint(mSegment, mPoint0, mFlag0);
}

// Matches, but the rebuild keeps it as assembly: it compares a constant in .rodata up to the first
// zero byte, and FLT_MAX has none. The game's word is the same (0x4FDED4).
#ifdef NON_MATCHING
void EVec3Decomp::Reset()
{
    mSegment = 0;
    mSegmentStart = 0;
    mTime = FLT_MAX;
    mSegmentEnd = GetLength(this, 1) + 1;
    ReadAllVs();
}
#endif

// Matches, but the rebuild keeps it as assembly: it compares a constant in .rodata up to the first
// zero byte, and FLT_MAX has none. The game's word is the same (0x4FDED8).
#ifdef NON_MATCHING
void EVec3Decomp::ResetEnd()
{
    mSegment = mNumKeys - 2;
    mSegmentEnd = mNumFrames - 1;
    mTime = -FLT_MAX;
    int length = GetLength(this, mSegment + 1);
    int start = mSegmentEnd - 1;
    mSegmentStart = start - length;
    ReadAllVs();
}
#endif

// Both ends of the current segment.
void EVec3Decomp::ReadAllVs()
{
    GetVPoint(mSegment, mPoint0, mFlag0);
    GetV(1, mSegment, mV0);
    int next = mSegment + 1;
    GetV(0, next, mV1);
    GetVPoint(next, mPoint1, mFlag1);
}

void EVec3Decomp::GetVPoint(int index, EVec3 &point, bool &flag)
{
    int bit = mStart + index * mPointBits + mLengthBits + field_0x20;
    flag = mBits->GetBit(bit);
    GetVecVal(bit + 1, point);
}

void EVec3Decomp::GetVecVal(int bit, EVec3 &v)
{
    for (int i = 0; i < 3; i++) {
        u8 bits = mValueBits;
        f32 value;
        if (mValueBits < 32)
            value = mBits->GetBits(bit, mValueBits);
        else
            value = mBits->GetFloat(bit);
        (&v.x)[i] = value * mScale[i] + mBase[i];
        bit += (s8)bits;
    }
}

void EVec3Decomp::GetKeyframe(int index, EVec3Keyframe &key)
{
    int point = mSegment;
    int bit = mStart + point * mPointBits;
    int frame = mSegmentStart;
    while (index < point) {
        int length = mBits->GetBits(bit, mLengthBits) + 1;
        frame -= length;
        bit -= mPointBits;
        point--;
    }
    while (point < index) {
        bit += mPointBits;
        int length = mBits->GetBits(bit, mLengthBits) + 1;
        frame += length;
        point++;
    }
    key.mFrame = frame;
    bit += mLengthBits;
    key.field_0x10 = field_0x24 * mBits->GetSignedBits(bit, field_0x20);
    bit += field_0x20;
    key.mFlag = mBits->GetBits(bit, 1) == 1;
    GetVecVal(bit + 1, key.mPoint);
}
