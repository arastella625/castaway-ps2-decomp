#include "base/core/EThreadMutex.h"
#include "base/ngc/EThread.h"

EMutex::~EMutex()
{
}

// The Wii forwards through the semaphore's vtable; PS2 knows the member's class and calls
// ESemaphore's functions directly.
bool EMutex::Acquire(u32 timeout)
{
    return mSem.Acquire(timeout);
}

bool EMutex::Release()
{
    return mSem.Release();
}

bool EMutex::Acquire(const char *file, int line, u32 timeout)
{
    return Acquire(timeout);
}

bool EMutex::Release(const char *file, int line)
{
    return Release();
}

EThreadMutex::~EThreadMutex()
{
}

#ifdef NON_MATCHING
// 51 of 55 words aligned (the verifier counts 4 of 55): only the join before the last
// mSem.Release() differs. The game fills the `bnez` delay slot with the increment and keeps
// the store before the call; ours moves the call's argument first. Tried: a goto loop as on
// Wii (size changes), a volatile count (worse), the increment in both branches (worse),
// EMutex::Release inlined (no change). The compare's operand order fixed one word.
// Wii: take mSem to read the owner; if another thread owns the lock, let go, wait for mLock
// to come free, and try again. The first acquisition takes mLock and records the thread.
// The timeout is not used: every wait is forever.
bool EThreadMutex::Acquire(u32 timeout)
{
    for (;;) {
        mSem.Acquire(0xFFFFFFFF);
        if (mCount == 0 || mOwner == EThread::GetCurrentThreadId())
            break;
        mSem.Release();
        mLock.mSem.Acquire(0xFFFFFFFF);
        mLock.mSem.Release();
    }
    if (mCount == 0) {
        mLock.mSem.Acquire(0xFFFFFFFF);
        mOwner = EThread::GetCurrentThreadId();
    }
    mCount++;
    mSem.Release();
    return 1;
}
#endif

// Wii: the last release frees mLock for the threads waiting in Acquire.
bool EThreadMutex::Release()
{
    mSem.Acquire(0xFFFFFFFF);
    if (mCount == 1) {
        mLock.mSem.Release();
        mOwner = 0;
    }
    mCount--;
    mSem.Release();
    return 1;
}
