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
    int length = GetLength(this, mSegment + 1);
    int start = mSegmentEnd - 1;
    mSegmentStart = start - length;
    ReadAllVs();
}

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

// As EQuat's. Name ours.
static inline void Lerp(EVec3 &out, f32 t, const EVec3 &a, const EVec3 &b)
{
    out = a + (b - a) * t;
}

// As ScalarDecomp::GetFrame, with a straight line where neither end has its flag set.
EVec3 EVec3Decomp::GetFrame(f32 frame)
{
    if (frame < 0.0f || frame > mNumFrames - 1)
        return EVec3(0.0f, 0.0f, 0.0f);
    if (!mBits)
        return EVec3(0.0f, 0.0f, 0.0f);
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
    EVec3 value;
    if (!mFlag0 && !mFlag1) {
        Lerp(value, t, mPoint0, mPoint1);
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

// The slope at a keyframe, on the side of the segment after it (0) or before it (1). The game
// reads the points through these addresses; `last` in the second case it reads directly.
void EVec3Decomp::GetV(int which, int index, EVec3 &v)
{
    EVec3Keyframe last;
    EVec3Keyframe key;
    EVec3Keyframe next;
    const EVec3Keyframe *b = &key;
    GetKeyframe(index, key);
    if (index == 0) {
        GetKeyframe(1, next);
        const EVec3Keyframe *c = &next;
        if (mNumKeys == 2) {
            v = c->mPoint - b->mPoint;
        } else {
            EVec3 other;
            GetV(0, 1, other);
            v = (c->mPoint - b->mPoint) * 1.5f - other * 0.5f;
        }
    } else if (index == mNumKeys - 1) {
        int before = mNumKeys - 2;
        GetKeyframe(before, last);
        if (mNumKeys == 2) {
            v = b->mPoint - last.mPoint;
        } else {
            EVec3 other;
            GetV(1, before, other);
            v = (b->mPoint - last.mPoint) * 1.5f - other * 0.5f;
        }
    } else {
        GetKeyframe(index - 1, last);
        GetKeyframe(index + 1, next);
        const EVec3Keyframe *a = &last;
        const EVec3Keyframe *c = &next;
        int before = key.mFrame - last.mFrame;
        int after = next.mFrame - key.mFrame;
        f32 part;
        if (which == 0)
            part = before;
        else
            part = after;
        part = part / (before + after);
        v = ((b->mPoint - a->mPoint) * (1.0f + key.field_0x10)
            + (c->mPoint - b->mPoint) * (1.0f - key.field_0x10)) * part;
    }
}

static inline void ReadFloat(const EBitArray *bits, int bit, f32 &value)
{
    value = bits->GetFloat(bit);
}

// The header, then the length of every segment, which add up to the number of frames.
void EVec3Decomp::Init(EBitArray *bits, int start)
{
    mBits = bits;
    int bit = start;
    mNumKeys = mBits->GetBits(bit, 20);
    bit += 20;
    mLengthBits = mBits->GetBits(bit, 5);
    bit += 5;
    field_0x20 = mBits->GetBits(bit, 5);
    bit += 5;
    if (field_0x20)
        field_0x24 = 1.0f / ((1 << (field_0x20 - 1)) - 1);
    else
        field_0x24 = 0.0f;
    mValueBits = mBits->GetBits(bit, 5);
    if (mValueBits == 0)
        mValueBits = 32;
    bit += 5;
    f32 step;
    if (mValueBits != 32)
        step = 1.0f / ((1 << mValueBits) - 1);
    else
        step = 1.0f;
    for (int i = 0; i < 3; i++) {
        mScale[i] = step * mBits->GetFloat(bit);
        bit += 32;
        ReadFloat(mBits, bit, mBase[i]);
        bit += 32;
    }
    mStart = bit;
    mPointBits = mLengthBits + field_0x20 + 1 + mValueBits * 3;
    mNumFrames = 0;
    for (int i = 0; i < mNumKeys; i++) {
        int length = GetLength(this, i) + 1;
        mNumFrames += length;
    }
    Reset();
}
