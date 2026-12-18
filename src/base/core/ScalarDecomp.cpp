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

#ifdef NON_MATCHING
// Words that differ (the verifier's count): NextSegment 73 of 103, LastSegment 79 of 103, Reset 9 of 61, ResetEnd 27 of 70.
// In Reset only registers differ, in the inlined EBitArray::GetBits: the game keeps `start` in a2
// and `end` in v1, ours has v1 and t1. Tried: no `shift` or no `end` local, both unsigned, the
// locals in another order, `start` moved on by count, and the sum in a local of the caller's.
#define FLT_MAX 3.40282347e+38F

static inline u32 GetLength(const ScalarDecomp *decomp, int point)
{
    return decomp->mBits->GetBits(decomp->mStart + point * decomp->mPointBits, decomp->mLengthBits);
}

void ScalarDecomp::NextSegment(f32 time)
{
    mSegmentStart = mSegmentEnd;
    mSegment++;
    mSegmentEnd = mSegmentEnd + 1 + GetLength(this, mSegment + 1);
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
    mSegmentEnd = mSegmentStart;
    mSegment--;
    mSegmentStart = mSegmentStart - 1 - GetLength(this, mSegment + 1);
    mSkipVs = mTime - time >= (mSegmentEnd - mSegmentStart) * (1.0f / 3.0f);
    if (!mSkipVs) {
        int next = mSegment + 1;
        GetV(1, mSegment, mV0);
        GetV(0, next, mV1);
    }
    mPoint1 = mPoint0;
    GetVPoint(mSegment, mPoint0);
}

void ScalarDecomp::Reset()
{
    mSegment = 0;
    mSegmentStart = 0;
    mTime = FLT_MAX;
    mSegmentEnd = GetLength(this, 1) + 1;
    ReadAllVs();
}

void ScalarDecomp::ResetEnd()
{
    mSegment = mNumKeys - 2;
    mSegmentEnd = mNumFrames - 1;
    mTime = -FLT_MAX;
    mSegmentStart = mSegmentEnd - 1 - GetLength(this, mSegment + 1);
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
