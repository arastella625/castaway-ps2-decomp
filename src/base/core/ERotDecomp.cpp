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

// Matches, but the rebuild keeps it as assembly: it compares a constant in .rodata up to the first
// zero byte, and FLT_MAX has none. The game's word is the same (0x4FDEBC).
#ifdef NON_MATCHING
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
#endif

// Matches, but the rebuild keeps it as assembly: it compares a constant in .rodata up to the first
// zero byte, and FLT_MAX has none. The game's word is the same (0x4FDEC0).
#ifdef NON_MATCHING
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
#endif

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

// Matches, but the rebuild keeps it as assembly: it compares a constant in .rodata up to the first
// zero byte, and FLT_MAX has none. The game's word is the same (0x4FDEC4).
#ifdef NON_MATCHING
void ERotDecomp1Dof::Reset()
{
    mSegment = 0;
    mSegmentStart = 0;
    mTime = FLT_MAX;
    mSegmentEnd = GetLength(this, 1) + 1;
    ReadAllAngles();
}
#endif

// Matches, but the rebuild keeps it as assembly: it compares a constant in .rodata up to the first
// zero byte, and FLT_MAX has none. The game's word is the same (0x4FDEC8).
#ifdef NON_MATCHING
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
#endif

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
