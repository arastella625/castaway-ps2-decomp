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

#ifdef NON_MATCHING
// Words that differ (the verifier's count): NextSegment 21 of 93, LastSegment 33 of 92, Reset 9 of 61, ResetEnd 27 of 70.
// In Reset only registers differ, in the inlined EBitArray::GetBits: the game keeps `start` in a2
// and `end` in v1, ours has v1 and t1. Tried: no `shift` or no `end` local, both unsigned, the
// locals in another order, `start` moved on by count, and the sum in a local of the caller's.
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
    mSegmentEnd = mSegmentEnd + 1 + GetLength(this, mSegment + 1);
    int next = mSegment + 1;
    GetV(1, mSegment, mV0);
    GetV(0, next, mV1);
    mPoint0 = mPoint1;
    mFlag0 = mFlag1;
    GetVPoint(next, mPoint1, mFlag1);
}

void EVec3Decomp::LastSegment(f32 time)
{
    mSegmentEnd = mSegmentStart;
    mSegment--;
    mSegmentStart = mSegmentStart - 1 - GetLength(this, mSegment + 1);
    int next = mSegment + 1;
    GetV(1, mSegment, mV0);
    GetV(0, next, mV1);
    mPoint1 = mPoint0;
    mFlag1 = mFlag0;
    GetVPoint(mSegment, mPoint0, mFlag0);
}

void EVec3Decomp::Reset()
{
    mSegment = 0;
    mSegmentStart = 0;
    mTime = FLT_MAX;
    mSegmentEnd = GetLength(this, 1) + 1;
    ReadAllVs();
}

void EVec3Decomp::ResetEnd()
{
    mSegment = mNumKeys - 2;
    mSegmentEnd = mNumFrames - 1;
    mTime = -FLT_MAX;
    mSegmentStart = mSegmentEnd - 1 - GetLength(this, mSegment + 1);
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
