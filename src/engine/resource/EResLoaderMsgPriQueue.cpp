#include "engine/resource/EResLoaderMsgPriQueue.h"

bool EResLoaderMsgPriQueue::Create(int capacity)
{
    mNodes = (Node *)MainHeap()->MallocWrapper(capacity * sizeof(Node), 0);
    mOwnsNodes = true;
    bool haveFree = mFree.Create(capacity, capacity);
    bool haveQueued = mQueued.Create(capacity, 0);
    if (mNodes && haveFree && haveQueued) {
        mFreeNodes = mNodes;
        for (int i = 0; i < capacity; i++) {
            Node *node = &mNodes[i];
            node->mMessage = 0;
            node->mPrev = 0;
            node->mNext = mNodes + i + 1;
            if (i == capacity - 1)
                node->mNext = 0;
            if (i != 0)
                node->mPrev = mNodes + i - 1;
        }
        mCapacity = capacity;
        return true;
    }
    if (mOwnsNodes) {
        MainHeap()->Free(mNodes);
        mNodes = 0;
        mOwnsNodes = false;
    }
    if (haveFree)
        mFree.Destroy();
    if (haveQueued)
        mQueued.Destroy();
    return false;
}

bool EResLoaderMsgPriQueue::Send(u32 message, bool wait)
{
    if (!mFree.Acquire(wait ? 0xFFFFFFFF : 0))
        return false;
    LockQueue(&mMutex);
    Node *node = mFreeNodes;
    mFreeNodes = node->mNext;
    if (mFreeNodes)
        mFreeNodes->mPrev = 0;
    node->mNext = 0;
    node->mPrev = 0;
    node->mMessage = message;
    node->mNext = mHead;
    if (mHead)
        mHead->mPrev = node;
    do {
        mHead = node;
    } while (0);
    mTotal++;
    mCount++;
    if ((u32)mCount > mPeak)
        mPeak = mCount;
    UnlockQueue(&mMutex);
    mQueued.Release();
    return true;
}

// Takes the oldest command, or the one before the last that was taken.
bool EResLoaderMsgPriQueue::Receive(u32 *message, bool wait)
{
    if (!mQueued.Acquire(wait ? 0xFFFFFFFF : 0))
        return false;
    LockQueue(&mMutex);
    if (message) {
        Node *node;
        if (!mCursor) {
            node = mHead;
            while (node && node->mNext)
                node = node->mNext;
            mCursor = node;
        }
        *message = mCursor->mMessage;
        Node *head = mHead;
        if (head == mCursor) {
            mHead = 0;
            if (head->mNext)
                mHead = head->mNext;
        }
        node = mCursor;
        if (node->mPrev) {
            node->mPrev->mNext = node->mNext;
            if (mCursor->mNext)
                mCursor->mNext->mPrev = mCursor->mPrev;
        } else if (node->mNext) {
            node->mNext->mPrev = 0;
        }
        mCursor = mCursor->mPrev;
        mFreeNodes->mPrev = node;
        node->mNext = mFreeNodes;
        node->mPrev = 0;
        mFreeNodes = node;
        mCount--;
    }
    UnlockQueue(&mMutex);
    mFree.Release();
    return true;
}

void EResLoaderMsgPriQueue::Destroy()
{
    DestroyInline();
}
