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
    int length = GetLength(this, mSegment + 1);
    int start = mSegmentEnd - 1;
    mSegmentStart = start - length;
    ReadAllVs();
}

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

// The frame's value: between keyframes a Hermite curve, or a straight line when the caller moves too fast for one.
f32 ScalarDecomp::GetFrame(f32 frame)
{
    if (frame < 0.0f || frame > mNumFrames - 1)
        return 0.0f;
    if (!mBits)
        return 0.0f;
    f32 end = mSegmentEnd;
    f32 start = mSegmentStart;
    if (frame > end) {
        // From the segment held now or back from the end, whichever is nearer.
        if (frame - end <= (mNumFrames - 1) - frame) {
            do {
                NextSegment(frame);
                end = mSegmentEnd;
            } while (frame > end);
            start = mSegmentStart;
        } else {
            ResetEnd();
            start = mSegmentStart;
            while (frame < start) {
                LastSegment(frame);
                start = mSegmentStart;
            }
            end = mSegmentEnd;
        }
    } else if (frame < start) {
        if (start - frame <= frame) {
            do {
                LastSegment(frame);
                start = mSegmentStart;
            } while (frame < start);
            end = mSegmentEnd;
        } else {
            Reset();
            end = mSegmentEnd;
            while (frame > end) {
                NextSegment(frame);
                end = mSegmentEnd;
            }
            start = mSegmentStart;
        }
    }
    f32 t = (frame - start) / (end - start);
    mTime = frame;
    f32 value;
    if (mSkipVs) {
        value = t * mPoint0 + (1.0f - t) * mPoint1; // BUG: the two ends are swapped
    } else {
        f32 t2 = t * t;
        f32 t3 = t2 * t;
        f32 h0 = 2.0f * t3 - 3.0f * t2 + 1.0f;
        f32 h1 = -2.0f * t3 + 3.0f * t2;
        f32 v1 = t3 - t2;
        f32 v0 = t3 - 2.0f * t2 + t;
        value = mPoint0 * h0 + mV0 * v0 + mPoint1 * h1 + mV1 * v1;
    }
    return value;
}

// The slope at a keyframe, on the side of the segment after it (0) or before it (1).
void ScalarDecomp::GetV(int which, int index, f32 &v)
{
    ScalarKeyframe last;
    ScalarKeyframe key;
    ScalarKeyframe next;
    GetKeyframe(index, key);
    if (index == 0) {
        GetKeyframe(1, next);
        if (mNumKeys == 2) {
            v = next.mPoint - key.mPoint;
        } else {
            f32 other;
            GetV(0, 1, other);
            v = (next.mPoint - key.mPoint) * 1.5f - other * 0.5f;
        }
    } else if (index == mNumKeys - 1) {
        GetKeyframe(index - 1, last);
        if (mNumKeys == 2) {
            v = key.mPoint - last.mPoint;
        } else {
            f32 other;
            GetV(1, index - 1, other);
            v = (key.mPoint - last.mPoint) * 1.5f - other * 0.5f;
        }
    } else {
        GetKeyframe(index - 1, last);
        GetKeyframe(index + 1, next);
        int before = key.mFrame - last.mFrame;
        int after = next.mFrame - key.mFrame;
        const ScalarKeyframe *a = &last;
        const ScalarKeyframe *b = &key;
        const ScalarKeyframe *c = &next;
        f32 part;
        if (which == 0)
            part = before;
        else
            part = after;
        part = part / (before + after);
        v = ((b->mPoint - a->mPoint) * (1.0f + key.field_0x8)
            + (c->mPoint - b->mPoint) * (1.0f - key.field_0x8)) * part;
    }
}

// The header, then the length of every segment, which add up to the number of frames.
void ScalarDecomp::Init(EBitArray *bits, int start)
{
    mBits = bits;
    mSkipVs = 0;
    int bit = start;
    mNumKeys = mBits->GetBits(bit, 20);
    bit += 20;
    mLengthBits = mBits->GetBits(bit, 5);
    bit += 5;
    field_0x3c = mBits->GetBits(bit, 5);
    bit += 5;
    if (field_0x3c)
        field_0x14 = 1.0f / ((1 << (field_0x3c - 1)) - 1);
    else
        field_0x14 = 0.0f;
    mValueBits = mBits->GetBits(bit, 5);
    bit += 5;
    if (mValueBits == 0)
        mValueBits = 32;
    f32 scale = mBits->GetFloat(bit);
    mScale = mValueBits == 32 ? scale : 1.0f / ((1 << mValueBits) - 1) * scale;
    bit += 32;
    mBase = mBits->GetFloat(bit);
    bit += 32;
    mPointBits = mLengthBits + field_0x3c + mValueBits;
    mStart = bit;
    mNumFrames = 0;
    for (int i = 0; i < mNumKeys; i++) {
        s16 length = GetLength(this, i) + 1;
        mNumFrames += length;
    }
    Reset();
}
