#include "base/core/EBitArray.h"
#include "base/core/ERotDecomp.h"
#include "base/core/engine/dependencies/EAHeap.h"

#define FLT_MAX 3.40282347e+38F

extern ProtectedAllocPool g_poolRotAnimDecompObjects; // 0x5311D8 (Wii name)

static inline void *AllocLocked(ProtectedAllocPool *pool)
{
    EMutexLock lock(&pool->mMutex);
    return pool->Alloc();
}

// A derived class's bigger object, or one more than the pool holds, comes from the main heap.
void *ERotDecomp::operator new(unsigned int size)
{
    if (size == sizeof(ERotDecomp)) {
        void *block = AllocLocked(&g_poolRotAnimDecompObjects);
        if (block)
            return block;
    }
    return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
}

void ERotDecomp::operator delete(void *block)
{
    if (g_poolRotAnimDecompObjects.Contains(block)) {
        EMutexLock lock(&g_poolRotAnimDecompObjects.mMutex);
        g_poolRotAnimDecompObjects.Free(block);
    } else {
        MainHeap()->Free(block);
    }
}

static inline ERotKeyframe *FindCached(ERotDecomp *decomp, int frame)
{
    for (int i = 0; i < 4; i++) {
        if (decomp->mCache[i].frame == frame)
            return &decomp->mCache[i].key;
    }
    return 0;
}

ERotKeyframe *ERotDecomp::GetCachedKeyFrame(int frame)
{
    for (int i = 0; i < 4; i++) {
        if (mCache[i].frame == frame)
            return &mCache[i].key;
    }
    return 0;
}

void ERotDecomp::CacheKeyFrame(const ERotKeyframe &key, int frame)
{
    if (!FindCached(this, frame)) {
        mCacheIndex = (mCacheIndex + 1) % 4;
        mCache[mCacheIndex].frame = frame;
        mCache[mCacheIndex].key = key;
    }
}

void *ERotDecomp1Dof::operator new(unsigned int size)
{
    return MainHeap()->MallocWrapper(size, 0);
}

void ERotDecomp1Dof::operator delete(void *block)
{
    MainHeap()->Free(block);
}

static inline int Min(int a, int b)
{
    return a < b ? a : b;
}

// The frames between a point and the one before, less one.
static inline u32 GetLength(const ERotDecomp *decomp, int point)
{
    return decomp->mBits->GetBits(decomp->mStart + point * decomp->mPointBits, decomp->mLengthBits);
}

inline EQuat ERotDecomp::GetPoint(int index, bool &flag)
{
    ERotKeyframe *key = GetCachedKeyFrame(index);
    if (!key) {
        int bit = mStart + index * mPointBits + mLengthBits + field_0x60;
        flag = mBits->GetBit(bit);
        EQuat q;
        GetQuatVal(bit + 1, q);
        return q;
    }
    flag = key->mFlag;
    return key->mRotation;
}

void ERotDecomp::NextSegment(f32 time)
{
    mSegmentStart = mSegmentEnd;
    mSegment++;
    int length = GetLength(this, mSegment + 1);
    int end = mSegmentEnd + 1;
    mSegmentEnd = end + length;
    int next = mSegment + 1;
    if (next > mNumKeys - 1)
        next = mNumKeys - 1;
    GetQ(1, mSegment, mQ0);
    GetQ(0, next, mQ1);
    mPoint0 = mPoint1;
    mFlag0 = mFlag1;
    mPoint1 = GetPoint(next, mFlag1);
}

void ERotDecomp::LastSegment(f32 time)
{
    mSegment--;
    mSegmentEnd = mSegmentStart;
    int length = GetLength(this, mSegment + 1);
    int start = mSegmentStart - 1;
    mSegmentStart = start - length;
    int next = mSegment + 1;
    GetQ(1, mSegment, mQ0);
    GetQ(0, next, mQ1);
    mPoint1 = mPoint0;
    mFlag1 = mFlag0;
    mPoint0 = GetPoint(mSegment, mFlag0);
}

void ERotDecomp::Reset()
{
    mSegment = 0;
    mSegmentStart = 0;
    mTime = FLT_MAX;
    field_0x94 = -1;
    mSegmentEnd = GetLength(this, 1) + 1;
    for (int i = 0; i < 4; i++)
        mCache[i].frame = -1;
    mCacheIndex = -1;
    ReadAllQs();
}

void ERotDecomp::ResetEnd()
{
    mSegment = mNumKeys - 2;
    mSegmentEnd = mNumFrames - 1;
    mTime = -FLT_MAX;
    int length = GetLength(this, mSegment + 1);
    int start = mSegmentEnd - 1;
    mSegmentStart = start - length;
    ReadAllQs();
}

void ERotDecomp::ReadAllQs()
{
    mPoint0 = GetPoint(mSegment, mFlag0);
    GetQ(1, mSegment, mQ0);
    int next = Min(mSegment + 1, mNumKeys - 1);
    mPoint1 = GetPoint(next, mFlag1);
    GetQ(0, next, mQ1);
}

static inline u32 GetLength(const ERotDecomp1Dof *decomp, int point)
{
    return decomp->mBits->GetBits(decomp->mStart + point * decomp->mPointBits, decomp->mLengthBits);
}

inline f32 ERotDecomp1Dof::ReadAngle(int bit) const
{
    if (mAngleBits == 32)
        return mBits->GetFloat(bit);
    return mAngleBase + mAngleScale * mBits->GetBits(bit, mAngleBits);
}

inline f32 ERotDecomp1Dof::GetPoint(int index) const
{
    int bit = mStart + index * mPointBits + mLengthBits + field_0x20;
    if (mAngleBits == 32)
        return mBits->GetFloat(bit);
    return mAngleBase + mAngleScale * mBits->GetBits(bit, mAngleBits);
}

void ERotDecomp1Dof::NextSegment(f32 time)
{
    mSegmentStart = mSegmentEnd;
    mSegment++;
    int length = GetLength(this, mSegment + 1);
    int end = mSegmentEnd + 1;
    mSegmentEnd = end + length;
    int next = mSegment + 1;
    mV0 = GetAngle(1, mSegment);
    mV1 = GetAngle(0, next);
    mAngle0 = mAngle1;
    mAngle1 = GetPoint(next);
}

void ERotDecomp1Dof::LastSegment(f32 time)
{
    mSegment--;
    mSegmentEnd = mSegmentStart;
    int length = GetLength(this, mSegment + 1);
    int start = mSegmentStart - 1;
    mSegmentStart = start - length;
    int next = mSegment + 1;
    mV0 = GetAngle(1, mSegment);
    mV1 = GetAngle(0, next);
    mAngle1 = mAngle0;
    mAngle0 = GetPoint(mSegment);
}

void ERotDecomp1Dof::Reset()
{
    mSegment = 0;
    mSegmentStart = 0;
    mTime = FLT_MAX;
    mSegmentEnd = GetLength(this, 1) + 1;
    ReadAllAngles();
}

void ERotDecomp1Dof::ResetEnd()
{
    mSegment = mNumKeys - 2;
    mSegmentEnd = mNumFrames - 1;
    mTime = -FLT_MAX;
    int length = GetLength(this, mSegment + 1);
    int start = mSegmentEnd - 1;
    mSegmentStart = start - length;
    ReadAllAngles();
}

void ERotDecomp1Dof::ReadAllAngles()
{
    mAngle0 = GetPoint(mSegment);
    mV0 = GetAngle(1, mSegment);
    int next = mSegment + 1;
    mAngle1 = GetPoint(next);
    mV1 = GetAngle(0, next);
}

void ERotDecomp1Dof::GetKeyframe(int index, ERotDecomp1DofKeyframe &key)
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
    key.field_0x8 = field_0x2c * mBits->GetSignedBits(bit, field_0x20);
    bit += field_0x20;
    key.mAngle = ReadAngle(bit);
}

void ERotDecomp::GetKeyframe(int index, ERotKeyframe &key)
{
    ERotKeyframe *cached = GetCachedKeyFrame(index);
    if (!cached) {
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
        key.field_0x14 = field_0x68 * mBits->GetSignedBits(bit, field_0x60);
        bit += field_0x60;
        key.mFlag = mBits->GetBits(bit, 1) == 1;
        GetQuatVal(bit + 1, key.mRotation);
        CacheKeyFrame(key, point);
    } else {
        key = *cached;
    }
}

static inline void ReadFloat(const EBitArray *bits, int bit, f32 &value)
{
    value = bits->GetFloat(bit);
}

static inline void ReadFraction(const ERotDecomp *decomp, int bit, f32 &value)
{
    value = decomp->mValueScale * decomp->mBits->GetSignedBits(bit, decomp->mValueBits);
}

// x, y and z, then the sign of w, whose size follows from the length being 1.
void ERotDecomp::GetQuatVal(int bit, EQuat &q)
{
    if (mValueBits != 32) {
        ReadFraction(this, bit, q.x);
        ReadFraction(this, bit + mValueBits, q.y);
        ReadFraction(this, bit + mValueBits * 2, q.z);
    } else {
        ReadFloat(mBits, bit, q.x);
        ReadFloat(mBits, bit + mValueBits, q.y);
        ReadFloat(mBits, bit + mValueBits * 2, q.z);
    }
    f32 rest = 1.0f - (q.x * q.x + q.y * q.y + q.z * q.z);
    bit += mValueBits * 3;
    bool negative = mBits->GetBit(bit);
    if (rest > 0.0f) {
        q.w = fastsqrtf(rest);
        if (negative)
            q.w = -q.w;
    } else {
        q.w = 0.0f;
    }
}

// Vector unit code: VF14 over its length goes to operand 0.
#define STORE_NORMALIZED                                                                       \
    "vmul.xyzw $vf15,$vf14,$vf14\n\t"                                                         \
    "vaddy.x $vf15,$vf15,$vf15y\n\t"                                                          \
    "vaddz.x $vf15,$vf15,$vf15z\n\t"                                                          \
    "vaddw.x $vf15,$vf15,$vf15w\n\t"                                                          \
    "vsqrt $Q,$vf15x\n\t"                                                                     \
    "vwaitq\n\t"                                                                              \
    "vaddq.x $vf15,$vf0,$Q\n\t"                                                               \
    "vnop\n\t"                                                                                \
    "vnop\n\t"                                                                                \
    "vdiv $Q,$vf0w,$vf15x\n\t"                                                                \
    "vsub.xyzw $vf16,$vf0,$vf0\n\t"                                                           \
    "vwaitq\n\t"                                                                              \
    "vmulq.xyzw $vf16,$vf14,$Q\n\t"                                                           \
    "sqc2 $vf16,0(%0)"

// The blend between two keyframes: a line between the inner two, then each end drawn in by t. Name ours.
static inline void Squad(EQuat &out, f32 t, const EQuat &from, const EQuat &q0, const EQuat &q1,
                         const EQuat &to)
{
    asm volatile("mfc1 $8,%1\n\t"
        "lqc2 $vf4,0(%3)\n\t"
        "qmtc2 $8,$vf8\n\t"
        "lqc2 $vf5,0(%4)\n\t"
        "vaddw.x $vf9,$vf0,$vf0w\n\t"
        "vsub.x $vf10,$vf9,$vf8\n\t"
        "lqc2 $vf6,0(%2)\n\t"
        "vmulax.xyzw $ACC,$vf4,$vf10x\n\t"
        "vmaddx.xyzw $vf11,$vf5,$vf8x\n\t"
        "lqc2 $vf7,0(%5)\n\t"
        "vmulax.xyzw $ACC,$vf6,$vf10x\n\t"
        "vmaddx.xyzw $vf12,$vf11,$vf8x\n\t"
        "vmulax.xyzw $ACC,$vf11,$vf10x\n\t"
        "vmaddx.xyzw $vf13,$vf7,$vf8x\n\t"
        "vmulax.xyzw $ACC,$vf12,$vf10x\n\t"
        "vmaddx.xyzw $vf14,$vf13,$vf8x\n\t"
        STORE_NORMALIZED
        : : "r"(&out), "f"(t), "r"(&from), "r"(&q0), "r"(&q1), "r"(&to) : "$8");
}

// As ScalarDecomp::GetFrame, with a straight line where neither end has its flag set.
EQuat ERotDecomp::GetFrame(f32 frame)
{
    if (frame < 0.0f || frame > mNumFrames - 1)
        return EQuat(0.0f, 0.0f, 0.0f, 1.0f);
    if (!mBits)
        return EQuat(0.0f, 0.0f, 0.0f, 1.0f);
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
    EQuat value;
    if (!mFlag0 && !mFlag1)
        value.Lerp(t, mPoint0, mPoint1);
    else
        Squad(value, t, mPoint0, mQ0, mQ1, mPoint1);
    return value;
}

#ifdef NON_MATCHING
// GetQ: 9 of 294 words differ, all in the last case: the game has the two frame counts in v1 and v0
// and the address of `last` in a1, and ours has them in a1, v0 and a2. Tried: every order of the
// counts, the pointers and Tangent's parameters; the sum, the quotient and the frames as variables;
// the sign chosen before, after or with a conditional; the case as an inline function.

// Towards `last` by a and towards `next` by b, the point c between those two, and then d of the way
// from `key` to that. Name ours.
static inline void Tangent(EQuat &out, const EQuat &key, const EQuat &last, const EQuat &next, f32 a, f32 b,
                           f32 c, f32 d)
{
    asm volatile("mfc1 $8,%4\n\t"
        "lqc2 $vf4,0(%1)\n\t"
        "qmtc2 $8,$vf7\n\t"
        "lqc2 $vf5,0(%2)\n\t"
        "vaddw.x $vf8,$vf0,$vf0w\n\t"
        "vsub.x $vf9,$vf8,$vf7\n\t"
        "lqc2 $vf6,0(%3)\n\t"
        "mfc1 $8,%5\n\t"
        "vmulax.xyzw $ACC,$vf4,$vf9x\n\t"
        "vmaddx.xyzw $vf10,$vf5,$vf7x\n\t"
        "qmtc2 $8,$vf7\n\t"
        "vaddw.x $vf8,$vf0,$vf0w\n\t"
        "vsub.x $vf9,$vf8,$vf7\n\t"
        "mfc1 $8,%6\n\t"
        "vmulax.xyzw $ACC,$vf4,$vf9x\n\t"
        "vmaddx.xyzw $vf11,$vf6,$vf7x\n\t"
        "qmtc2 $8,$vf7\n\t"
        "vaddw.x $vf8,$vf0,$vf0w\n\t"
        "vsub.x $vf9,$vf8,$vf7\n\t"
        "mfc1 $8,%7\n\t"
        "vmulax.xyzw $ACC,$vf10,$vf9x\n\t"
        "vmaddx.xyzw $vf12,$vf11,$vf7x\n\t"
        "qmtc2 $8,$vf7\n\t"
        "vaddw.x $vf8,$vf0,$vf0w\n\t"
        "vsub.x $vf9,$vf8,$vf7\n\t"
        "vmulax.xyzw $ACC,$vf4,$vf9x\n\t"
        "vmaddx.xyzw $vf14,$vf12,$vf7x\n\t"
        STORE_NORMALIZED
        : : "r"(&out), "r"(&key), "r"(&last), "r"(&next), "f"(a), "f"(b), "f"(c), "f"(d) : "$8");
}

// The inner point of the blend beside a keyframe, for the segment after it (0) or before it (1).
void ERotDecomp::GetQ(int which, int index, EQuat &q)
{
    ERotKeyframe last;
    ERotKeyframe key;
    ERotKeyframe next;
    GetKeyframe(index, key);
    const ERotKeyframe *b = &key;
    if (index == 0) {
        GetKeyframe(1, next);
        const ERotKeyframe *c = &next;
        q.Lerp((1.0f + key.field_0x14) * 0.5f, b->mRotation, c->mRotation);
    } else if (index == mNumKeys - 1) {
        GetKeyframe(mNumKeys - 2, last);
        q.Lerp((1.0f - key.field_0x14) * 0.5f, b->mRotation, last.mRotation);
    } else {
        GetKeyframe(index - 1, last);
        GetKeyframe(index + 1, next);
        const ERotKeyframe *a = &last;
        const ERotKeyframe *c = &next;
        int before = key.mFrame - last.mFrame;
        int after = next.mFrame - key.mFrame;
        f32 part;
        f32 sign;
        if (which == 0) {
            sign = 1.0f;
            part = before;
        } else {
            sign = -1.0f;
            part = after;
        }
        part = part / (before + after);
        Tangent(q, b->mRotation, a->mRotation, c->mRotation, -(key.field_0x14 + 1.0f) * 0.5f,
                (1.0f - key.field_0x14) * 0.5f, 0.5f, sign * part * -2.0f);
    }
}
#endif

// The header, then the length of every segment, which add up to the number of frames.
void ERotDecomp::Init(EBitArray *bits, int start)
{
    mBits = bits;
    int bit = start;
    mNumKeys = mBits->GetBits(bit, 20);
    bit += 20;
    mLengthBits = mBits->GetBits(bit, 5);
    bit += 5;
    field_0x60 = mBits->GetBits(bit, 5);
    bit += 5;
    if (field_0x60)
        field_0x68 = 1.0f / ((1 << (field_0x60 - 1)) - 1);
    else
        field_0x68 = 0.0f;
    mValueBits = mBits->GetBits(bit, 5);
    if (mValueBits == 0)
        mValueBits = 32;
    bit += 5;
    mValueScale = 1.0f / ((1 << (mValueBits - 1)) - 1);
    mStart = bit;
    mPointBits = mLengthBits + 1 + field_0x60 + mValueBits * 3 + 1;
    mNumFrames = 0;
    for (int i = 0; i < mNumKeys; i++) {
        int length = GetLength(this, i) + 1;
        mNumFrames += length;
    }
    Reset();
}

void ERotDecomp1Dof::Init(EBitArray *bits, int start)
{
    mBits = bits;
    int bit = start;
    ReadFloat(mBits, bit, mAxis.x);
    bit += 32;
    ReadFloat(mBits, bit, mAxis.y);
    bit += 32;
    ReadFloat(mBits, bit, mAxis.z);
    bit += 32;
    mNumKeys = mBits->GetBits(bit, 20);
    bit += 20;
    mLengthBits = mBits->GetBits(bit, 5);
    bit += 5;
    field_0x20 = mBits->GetBits(bit, 5);
    bit += 5;
    if (field_0x20)
        field_0x2c = 1.0f / ((1 << (field_0x20 - 1)) - 1);
    else
        field_0x2c = 0.0f;
    mAngleBits = mBits->GetBits(bit, 5);
    if (mAngleBits == 0)
        mAngleBits = 32;
    bit += 5;
    if (mAngleBits != 32) {
        mAngleScale = mBits->GetFloat(bit) * (1.0f / ((1 << mAngleBits) - 1));
        bit += 32;
        mAngleBase = mBits->GetFloat(bit);
        bit += 32;
    } else {
        bit += 64;
        mAngleBase = 0.0f;
        mAngleScale = 1.0f;
    }
    mStart = bit;
    mPointBits = mLengthBits + field_0x20 + mAngleBits;
    mNumFrames = 0;
    for (int i = 0; i < mNumKeys; i++) {
        int length = GetLength(this, i) + 1;
        mNumFrames += length;
    }
    Reset();
}

#define PI 3.14159265f

static inline void WrapAngle(f32 &angle)
{
    while (angle > PI)
        angle -= 2.0f * PI;
    while (angle < -PI)
        angle += 2.0f * PI;
}

// Turns `angle` until it is within half a turn of `other`.
static inline void WrapNear(f32 &angle, f32 other)
{
    while (angle - other > PI)
        angle -= 2.0f * PI;
    while (angle - other < -PI)
        angle += 2.0f * PI;
}

#ifdef NON_MATCHING
// GetFrame and GetAngle: every word matches but the nop after the compare in the loops of WrapNear
// that add (3 loops here, 6 in GetAngle; the later loops then align differently). Such a loop is six
// instructions without that nop, so tools/asm_filter.py hides its branch without padding it, and the
// assembler no longer sees that a branch follows the compare. With one nop kept there, both match.
EQuat ERotDecomp1Dof::GetFrame(f32 frame)
{
    if (frame < 0.0f || frame > mNumFrames - 1)
        return EQuat(0.0f, 0.0f, 0.0f, 1.0f);
    if (!mBits)
        return EQuat(0.0f, 0.0f, 0.0f, 1.0f);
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
    f32 angle0 = mAngle0;
    f32 angle1 = mAngle1;
    WrapAngle(angle0);
    WrapAngle(angle1);
    WrapNear(angle1, angle0);
    f32 base = angle0;
    f32 slope0 = mV0;
    f32 slope1 = mV1;
    if (__builtin_fabsf(slope0 - slope1) == PI)
        slope0 = slope1;
    WrapNear(slope0, base);
    WrapNear(slope1, angle0);
    f32 t2 = t * t;
    f32 t3 = t2 * t;
    f32 h0 = 2.0f * t3 - 3.0f * t2 + 1.0f;
    f32 h1 = -2.0f * t3 + 3.0f * t2;
    f32 v1 = t3 - t2;
    f32 v0 = t3 - 2.0f * t2 + t;
    return EQuat(mAxis, angle0 * h0 + slope0 * v0 + angle1 * h1 + slope1 * v1);
}
#endif

#ifdef NON_MATCHING
// As GetFrame.
// The slope at a keyframe, on the side of the segment after it (0) or before it (1).
f32 ERotDecomp1Dof::GetAngle(int which, int index)
{
    ERotDecomp1DofKeyframe last;
    ERotDecomp1DofKeyframe key;
    ERotDecomp1DofKeyframe next;
    f32 nextAngle;
    f32 nextSlope;
    f32 lastAngle;
    f32 slope;
    GetKeyframe(index, key);
    f32 angle = key.mAngle;
    if (index == 0) {
        GetKeyframe(1, next);
        nextAngle = next.mAngle;
        WrapNear(nextAngle, angle);
        if (mNumKeys == 2) {
            slope = nextAngle - angle;
        } else {
            nextSlope = GetAngle(0, index + 1);
            WrapNear(nextSlope, angle);
            slope = (nextAngle - angle) * 1.5f - nextSlope * 0.5f;
        }
    } else if (index == mNumKeys - 1) {
        GetKeyframe(mNumKeys - 2, last);
        lastAngle = last.mAngle;
        WrapNear(angle, lastAngle);
        if (mNumKeys == 2) {
            slope = angle - lastAngle;
        } else {
            f32 lastSlope = GetAngle(1, index - 1);
            WrapNear(lastSlope, lastAngle);
            slope = (angle - lastAngle) * 1.5f - lastSlope * 0.5f;
        }
    } else {
        GetKeyframe(index - 1, last);
        GetKeyframe(index + 1, next);
        lastAngle = last.mAngle;
        int before = key.mFrame - last.mFrame;
        int after = next.mFrame - key.mFrame;
        nextAngle = next.mAngle;
        WrapNear(angle, lastAngle);
        WrapNear(nextAngle, lastAngle);
        f32 part;
        if (which == 0)
            part = before;
        else
            part = after;
        part = part / (before + after);
        slope = ((angle - lastAngle) * (1.0f + key.field_0x8)
            + (nextAngle - angle) * (1.0f - key.field_0x8)) * part;
    }
    return slope;
}
#endif
