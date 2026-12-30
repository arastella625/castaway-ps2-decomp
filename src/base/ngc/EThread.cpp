#include "base/ngc/EThread.h"
#include "base/ngc/EEKernel.h"
#include "base/ngc/ESemaphore.h"
#include "common/eastl.h"
#include "base/core/engine/dependencies/EAHeap.h"

inline void EThread::DeallocateStackInline()
{
    if (mOwnsStack) {
        MainHeap()->Free(mStack);
        mOwnsStack = 0;
    }
    mStack = 0;
    mStackSize = 0;
    mStackPainted = 0;
}

// Wii: unlinks the thread, then exits it if it is the caller, or kills and deletes it and
// frees its stack. PS2 inlines DeallocateStack here.
void EThread::Destroy()
{
    EThreadList *list = &_threadList;
    if (list->mHead == this)
        list->mHead = mNext;
    else
        mPrev->mNext = mNext;
    if (list->mTail == this)
        list->mTail = mPrev;
    else
        mNext->mPrev = mPrev;

    if (IsCallingThread()) {
        mThreadId = -1;
        ExitDeleteThread();
        return;
    }
    TerminateThread(mThreadId);
    DeleteThread(mThreadId);
    mThreadId = -1;
    DeallocateStackInline();
}

void EThread::Main()
{
}

EThread::EThread()
{
    mThreadId = -1;
    mName = "";
    mPrev = 0;
    mNext = 0;
    mStack = 0;
    mStackSize = 0;
    mOwnsStack = 0;
    mStackPainted = 0;
}

EThread::~EThread()
{
    if (mThreadId >= 0)
        Destroy();
    DeallocateStack();
}

void EThread::DeallocateStack()
{
    DeallocateStackInline();
}

bool EThread::IsCallingThread()
{
    return mThreadId == GetCurrentThreadId();
}

int EThread::GetCurrentThreadId()
{
    return GetThreadId();
}

void EThread::AttachToCallingThread()
{
    Attach(GetCurrentThreadId());
}

void EThread::ValidateAllStacks()
{
}

void EThread::PrintAllThreads()
{
    for (EThread *thread = _threadList.mHead; thread; thread = thread->mNext) {
    }
}

// Wii: the given stack, or one from the main heap (64-byte aligned) that the thread then
// owns; either way filled with 0xDB.
bool EThread::SetupStack(int size, void *stack)
{
    DeallocateStack();
    if (stack) {
        mStack = stack;
        mOwnsStack = 0;
    } else {
        mStack = MainHeap()->MallocAlignedWrapper(size, 0x40, 0, 0);
        mStackPainted = 0;
        if (!mStack)
            return 0;
        mOwnsStack = 1;
    }
    mStackSize = size;
    memset(mStack, 0xDBDBDBDB, size);
    mStackPainted = 1;
    return 1;
}

// Wii: links the thread at the list's tail, then creates the kernel thread, which starts in
// ThreadEntryPoint with this object.
bool EThread::Create(int priority, int size, void *stack)
{
    if (!SetupStack(size, stack))
        return 0;
    EThreadList *list = &_threadList;
    mPrev = list->mTail;
    if (list->mTail)
        list->mTail->mNext = this;
    else
        list->mHead = this;
    mNext = 0;
    list->mTail = this;

    ThreadParam param;
    param.entry = ThreadEntryPoint;
    param.stack = mStack;
    param.stackSize = mStackSize;
    param.initPriority = priority;
    param.gpReg = &_gp;
    param.option = (unsigned int)this;
    int id = CreateThread(&param);
    if (id >= 0) {
        mThreadId = id;
        return 1;
    }
    DeallocateStackInline();
    return 0;
}

void EThread::ThreadEntryPoint(void *thread)
{
    ((EThread *)thread)->Main();
}

ESemaphore::ESemaphore()
{
    mSemaId = -1;
}

ESemaphore::~ESemaphore()
{
    if (mSemaId >= 0)
        Destroy();
}

void ESemaphore::Destroy()
{
    DeleteSema(mSemaId);
    mSemaId = -1;
}

#ifdef NON_MATCHING
// ESemaphore::Create (0x3E1E38): 6 of 25 words differ (the game has 24). The game copies
// count into a new register and overrides it with movn when the second argument is not -1; every
// spelling tried either does that into maxCount's own register (the ternary in either
// order, a local set to count and then overridden, a u32 compare: 19 words) or keeps a
// move more (this one), and the order of the statements or of the SemaParam stores
// changes nothing.
bool ESemaphore::Create(int maxCount, int count)
{
    if (count == -1)
        count = maxCount;
    mCount = count;
    mWaiting = 0;
    mMaxCount = maxCount;
    SemaParam param;
    param.initCount = 1;
    param.maxCount = 2;
    param.option = (unsigned int)this;
    int id = CreateSema(&param);
    if (id < 0)
        return 0;
    mSemaId = id;
    return 1;
}
#endif

// A volatile read: the game keeps the load out of the return's delay slot, as GCC does only
// for a volatile access. GetCount, below, fills the slot.
int ESemaphore::GetCount()
{
    return mCount;
}

int ESemaphore::GetMaxCount()
{
    return mMaxCount;
}

// Takes over a thread that something else made: its stack is not ours to free. Only the stack's
// lowest 0xC00 bytes are painted, because the thread is running on the rest.
void EThread::Attach(int threadId)
{
    if (mOwnsStack) {
        MainHeap()->Free(mStack);
        mOwnsStack = 0;
    }
    mThreadId = threadId;
    mStack = 0;
    mStackSize = 0;
    mStackPainted = 0;
    mStack = GetStack();
    mStackSize = GetStackSize();
    mOwnsStack = 0;
    if (mStack) {
        memset(mStack, 0xDBDBDBDB, 0xC00);
        mStackPainted = 1;
    }
    EThreadList *list = &_threadList;
    mPrev = list->mTail;
    if (list->mTail)
        list->mTail->mNext = this;
    else
        list->mHead = this;
    mNext = 0;
    list->mTail = this;
}

void EThread::Start()
{
    ThreadParam param;
    ReferThreadStatus(mThreadId, &param);
    switch (param.status) {
    case THS_RUN:
    case THS_READY:
        break;
    case THS_DORMANT:
        StartThread(mThreadId, this);
        break;
    case THS_SUSPEND:
        ResumeThread(mThreadId);
        break;
    case THS_WAIT:
        WakeupThread(mThreadId);
        break;
    case THS_WAITSUSPEND:
        WakeupThread(mThreadId);
        ResumeThread(mThreadId);
        break;
    }
}

void EThread::Suspend()
{
    if (IsCallingThread())
        SleepThread();
    else
        SuspendThread(mThreadId);
}

void EThread::SetPriority(int priority)
{
    ChangeThreadPriority(mThreadId, priority);
}

void *EThread::GetStack()
{
    ThreadParam param;
    ReferThreadStatus(mThreadId, &param);
    return param.stack;
}

int EThread::GetStackSize()
{
    if (!mStackSize) {
        ThreadParam param;
        ReferThreadStatus(mThreadId, &param);
        mStackSize = param.stackSize;
    }
    return mStackSize;
}

#ifdef NON_MATCHING
// Not compared: tools/asm_filter.py refuses DisableInterrupts' loop (see PPMMutexLock in
// base/core/GeneralAllocator.cpp).
// Waits only when the timeout is forever; any other value is a single try.
bool ESemaphore::Acquire(u32 timeout)
{
    DisableInterrupts();
    if (timeout == 0xFFFFFFFF) {
        while (mCount == 0) {
            mWaiting++;
            EnableInterrupts();
            WaitSema(mSemaId);
            DisableInterrupts();
        }
    }
    bool acquired = false;
    if (mCount) {
        mCount--;
        acquired = true;
    }
    EnableInterrupts();
    return acquired;
}

bool ESemaphore::Release()
{
    DisableInterrupts();
    if (mCount < mMaxCount)
        mCount++;
    if (mWaiting) {
        mWaiting--;
        EnableInterrupts();
        SignalSema(mSemaId);
    } else {
        EnableInterrupts();
    }
    return true;
}
#endif

void ESemaphore::ReleaseFromInterrupt()
{
    if (mCount < mMaxCount)
        mCount++;
    if (mWaiting) {
        mWaiting--;
        iSignalSema(mSemaId);
    }
}

void EThread::ValidateStack()
{
}
