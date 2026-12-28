#include "base/core/GeneralAllocator.h"
#include "base/ngc/EEKernel.h"
#include "common/StringFunctions.h"
#include "common/eastl.h"

namespace EA {
namespace Allocator {

GeneralAllocator::GeneralAllocator(void *core, u32 size, bool shouldFreeCore, bool shouldTrimCore,
                                   CoreFreeFunction coreFree, void *context)
{
    field_0x0 = 0;
    mFastBinFlags = 0;
    field_0x8 = true;
    memset(mFastBins, 0, sizeof(mFastBins));
    memset(mBins, 0, sizeof(mBins));
    memset(mBinBitmap, 0, sizeof(mBinBitmap));
    mTopChunk = 0;
    mLastRemainder = 0;
    memset(&mHeadCoreBlock, 0, sizeof(mHeadCoreBlock));
    field_0x478 = 0;
    field_0x47c = 0;
    field_0x480 = true;
    field_0x484 = false;
    field_0x488 = 9;
    field_0x489 = 10;
    field_0x48c = 0;
    field_0x490 = 0;
    field_0x494 = 0;
    field_0x498 = 0;
    field_0x49c = 0;
    field_0x4a0 = 0;
    field_0x4a4 = 0;
    field_0x4a8 = 0;
    field_0x4ac = 0;
    memset(field_0x4b0, 0, sizeof(field_0x4b0));
    field_0x4c0 = 0;
    field_0x4c4 = 0;
    field_0x4c8 = 0x100;
    mAssertionFailureFunction = 0;
    mAssertionFailureContext = 0;
    mTraceFunction = 0;
    mTraceContext = 0;
    field_0x4dc = 0;
    field_0x4e0 = 0;
    field_0x4e4 = 0;
    field_0x4e8 = 0x1000;
    field_0x4ec = 0x400000;
    field_0x4f0 = 0x100000;
    field_0x4f4 = 0;
    mName[0] = 0;
    mHeapID = 0;
    mMutex = 0;
    memset(mMutexData, 0, sizeof(mMutexData));
    mFillFree = 0xDD;
    mFillDelayedFree = 0xDE;
    mFillNew = 0xCD;
    mFillGuard = 0xAB;
    mFillUnusedCore = 0xFE;
    field_0x565 = 0;
    mAssertionFailureFunction = AssertionFailureFunctionDefault;
    mAssertionFailureContext = this;
    mTraceFunction = TraceFunctionDefault;
    mTraceContext = this;
    Init(core, size, shouldFreeCore, shouldTrimCore, coreFree, context);
}

void GeneralAllocator::AssertionFailureFunctionDefault(const char *text, void *context)
{
    TraceFunctionDefault(text, context);
}

void GeneralAllocator::SetAssertionFailureFunction(DebugFunction function, void *context)
{
    mAssertionFailureFunction = function;
    mAssertionFailureContext = context;
}

void GeneralAllocator::TraceFunctionDefault(const char *text, void *context)
{
}

void *GeneralAllocator::Malloc(u32 size, int flags)
{
    PPMMutexAutoLock lock(mMutex);
    return MallocInternal(size, flags);
}

void GeneralAllocator::Free(void *block)
{
    PPMMutexAutoLock lock(mMutex);
    FreeInternal(block);
}

void *GeneralAllocator::MallocAligned(u32 size, u32 alignment, u32 offset, int flags)
{
    PPMMutexAutoLock lock(mMutex);
    return MallocAlignedInternal(size, alignment, offset, flags);
}

void *GeneralAllocator::Calloc(u32 count, u32 size, int flags)
{
    PPMMutexAutoLock lock(mMutex);
    return CallocInternal(count, size, flags);
}

// The size word before a block includes the word itself. Up to 32 bytes are cleared a word at a
// time, the rest by memset.
void *GeneralAllocator::CallocInternal(u32 count, u32 size, int flags)
{
    void *block = MallocInternal(count * size, flags);
    if (block) {
        u32 blockSize = ((u32 *)block)[-1] & 0x7FFFFFF8;
        if (blockSize - 4 > 32) {
            memset(block, 0, blockSize - 4);
        } else {
            u32 *word = (u32 *)block;
            switch (((long)blockSize - 4) / 4) {
            case 8: *word++ = 0;
            case 7: *word++ = 0;
            case 6: *word++ = 0;
            case 5: *word++ = 0;
            case 4: *word++ = 0;
            case 3: *word++ = 0;
            case 2: *word++ = 0;
            case 1: *word++ = 0;
            }
        }
    }
    return block;
}

void GeneralAllocator::SetAllocatorName(const char *name)
{
    if (name) {
        strncpy(mName, name, sizeof(mName));
        mName[sizeof(mName) - 1] = 0;
    }
}

void GeneralAllocator::UnlinkCoreBlock(CoreBlock *block)
{
    block->mPrev->mNext = block->mNext;
    block->mNext->mPrev = block->mPrev;
}

GeneralAllocator::CoreBlock *GeneralAllocator::FindCoreBlockForAddress(const void *address) const
{
    for (CoreBlock *block = mHeadCoreBlock.mPrev; block != &mHeadCoreBlock; block = block->mPrev) {
        if ((u32)address >= (u32)block && (u32)address < (u32)block + block->mSize)
            return block;
    }
    return 0;
}

// Gives a block back to whoever supplied it. Returns whether there was someone to take it.
bool GeneralAllocator::FreeCore(CoreBlock *block, bool trim)
{
    bool freed = false;
    if (block->mShouldFree || (trim && block->mShouldTrim)) {
        if (block->mCoreFree) {
            block->mCoreFree(this, block, block->mSize, block->mContext);
            freed = true;
        }
    }
    return freed;
}

} // namespace Allocator
} // namespace EA

#ifdef NON_MATCHING
// What the heaps' mutex pointer points to: a recursive lock whose count is kept here, with a
// kernel semaphore only for the waits. The field names are ours.
struct PPMMutex {
    int mSemaId;           // 0x0
    volatile int mOwner;   // 0x4  the holder's thread id
    volatile int mCount;   // 0x8
    volatile int mWaiting; // 0xC
};

// Not compared: tools/asm_filter.py refuses DisableInterrupts' loop. The filter does not count
// inline assembly, so the loop looks shorter than its six instructions.
int PPMMutexLock(void *block)
{
    PPMMutex *mutex = (PPMMutex *)block;
    int thread = GetThreadId();
    if (mutex->mCount && mutex->mOwner == thread) {
        mutex->mCount++;
    } else {
        DisableInterrupts();
        while (mutex->mCount) {
            mutex->mWaiting++;
            EnableInterrupts();
            WaitSema(mutex->mSemaId);
            DisableInterrupts();
        }
        mutex->mOwner = thread;
        mutex->mCount++;
        EnableInterrupts();
    }
    return mutex->mCount;
}

int PPMMutexUnlock(void *block)
{
    PPMMutex *mutex = (PPMMutex *)block;
    DisableInterrupts();
    mutex->mCount--;
    int count = mutex->mCount;
    if (count == 0 && mutex->mWaiting) {
        mutex->mWaiting--;
        EnableInterrupts();
        SignalSema(mutex->mSemaId);
    } else {
        EnableInterrupts();
    }
    return count;
}
#endif
