#include "base/core/EBitArray.h"
#include "base/core/ScalarDecomp.h"
#include "base/core/engine/dependencies/EAHeap.h"

void *ScalarDecomp::operator new(unsigned int size)
{
    return MainHeap()->MallocWrapper(size, 0);
}

void ScalarDecomp::operator delete(void *block)
{
    MainHeap()->Free(block);
}

#define FLT_MAX 3.40282347e+38F

static inline u32 GetLength(const ScalarDecomp *decomp, int point)
{
    return decomp->mBits->GetBits(decomp->mStart + point * decomp->mPointBits, decomp->mLengthBits);
}

void ScalarDecomp::NextSegment(f32 time)
{
    mSegmentStart = mSegmentEnd;
    mSegment++;
    int length = GetLength(this, mSegment + 1);
    int end = mSegmentEnd + 1;
    mSegmentEnd = end + length;
    mSkipVs = time - mTime >= (mSegmentEnd - mSegmentStart) * (1.0f / 3.0f);
    int next = mSegment + 1;
    if (!mSkipVs) {
        GetV(1, mSegment, mV0);
        GetV(0, next, mV1);
    }
    mPoint0 = mPoint1;
    GetVPoint(next, mPoint1);
}

void ScalarDecomp::LastSegment(f32 time)
{
    mSegment--;
    mSegmentEnd = mSegmentStart;
    int length = GetLength(this, mSegment + 1);
    int start = mSegmentStart - 1;
    mSegmentStart = start - length;
    mSkipVs = mTime - time >= (mSegmentEnd - mSegmentStart) * (1.0f / 3.0f);
    int next = mSegment + 1;
    if (!mSkipVs) {
        GetV(1, mSegment, mV0);
        GetV(0, next, mV1);
    }
    mPoint1 = mPoint0;
    GetVPoint(mSegment, mPoint0);
}

// Matches, but the rebuild keeps it as assembly: it compares a constant in .rodata up to the first
// zero byte, and FLT_MAX has none. The game's word is the same (0x4FDEDC).
#ifdef NON_MATCHING
void ScalarDecomp::Reset()
{
    mSegment = 0;
    mSegmentStart = 0;
    mTime = FLT_MAX;
    mSegmentEnd = GetLength(this, 1) + 1;
    ReadAllVs();
}
#endif

// Matches, but the rebuild keeps it as assembly: it compares a constant in .rodata up to the first
// zero byte, and FLT_MAX has none. The game's word is the same (0x4FDEE0).
#ifdef NON_MATCHING
void ScalarDecomp::ResetEnd()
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

void ScalarDecomp::ReadAllVs()
{
    GetVPoint(mSegment, mPoint0);
    GetV(1, mSegment, mV0);
    int next = mSegment + 1;
    GetV(0, next, mV1);
    GetVPoint(next, mPoint1);
}

void ScalarDecomp::GetVPoint(int index, f32 &point)
{
    GetVal(mStart + index * mPointBits + mLengthBits + field_0x3c, point);
}

void ScalarDecomp::GetVal(int bit, f32 &value)
{
    f32 scale = mScale;
    f32 base = mBase;
    f32 raw;
    if (mValueBits < 32)
        raw = mBits->GetBits(bit, mValueBits);
    else
        raw = mBits->GetFloat(bit);
    value = raw * scale + base;
}

void ScalarDecomp::GetKeyframe(int index, ScalarKeyframe &key)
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
    key.field_0x8 = field_0x14 * mBits->GetSignedBits(bit, field_0x3c);
    bit += field_0x3c;
    GetVal(bit, key.mPoint);
}
