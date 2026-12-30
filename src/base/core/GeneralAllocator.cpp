#include "base/core/GeneralAllocator.h"
#include "base/ngc/EEKernel.h"
#include "common/StringFunctions.h"
#include "common/eastl.h"

namespace EA {
namespace Allocator {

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
