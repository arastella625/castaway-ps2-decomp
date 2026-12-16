#include "base/core/EMsgQueue.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "base/ngc/EEKernel.h"

EMsgQueue::EMsgQueue()
{
    mCapacity = 0;
    mOwnsBuffer = 0;
    mSendCount = 0;
    mMaxCount = 0;
}

EMsgQueue::~EMsgQueue()
{
    if (mCapacity)
        Destroy();
}

// Wii: the buffer and both semaphores, all three or none: on a failure the ones made are
// undone.
bool EMsgQueue::Create(int count)
{
    mBuffer = (u32 *)MainHeap()->MallocWrapper((count + 1) * 4, 0);
    mOwnsBuffer = 1;
    bool freeSlots = mFreeSlots.Create(count, count);
    bool messages = mMessages.Create(count, 0);
    if (mBuffer && freeSlots && messages) {
        mCapacity = count + 1;
        mHead = 0;
        mTail = 0;
        return 1;
    }
    if (mOwnsBuffer) {
        MainHeap()->Free(mBuffer);
        mBuffer = 0;
        mOwnsBuffer = 0;
    }
    if (freeSlots)
        mFreeSlots.Destroy();
    if (messages)
        mMessages.Destroy();
    return 0;
}

void EMsgQueue::Destroy()
{
    mCapacity = 0;
    mFreeSlots.Destroy();
    mMessages.Destroy();
    if (mOwnsBuffer) {
        MainHeap()->Free(mBuffer);
        mBuffer = 0;
        mOwnsBuffer = 0;
    }
}

// Wii: waits for a free slot (forever, or not at all), writes the message with interrupts
// off, then counts it in the message semaphore and keeps the high-water mark.
bool EMsgQueue::Send(u32 message, bool wait)
{
    if (!mFreeSlots.Acquire(wait ? ~0u : 0))
        return 0;
    DI();
    mBuffer[mHead] = message;
    mHead = (mHead + 1) % mCapacity;
    mSendCount++;
    EI();
    mMessages.Release();
    if (mMaxCount < GetCount())
        mMaxCount = GetCount();
    return 1;
}

int EMsgQueue::GetCount()
{
    int head = mHead;
    if (head < mTail)
        head += mCapacity;
    return head - mTail;
}

bool EMsgQueue::Receive(u32 *message, bool wait)
{
    if (!mMessages.Acquire(wait ? 0xFFFFFFFF : 0))
        return false;
    DI();
    if (message)
        *message = mBuffer[mTail];
    mTail = (mTail + 1) % mCapacity;
    EI();
    mFreeSlots.Release();
    return true;
}
