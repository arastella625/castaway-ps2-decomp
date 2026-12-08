#include "base/ngc/EThread.h"
#include "base/ngc/EEKernel.h"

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
    field_0x18 = 0;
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
