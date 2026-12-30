#ifndef ENGINE_RESOURCE_ERESLOADERMSGPRIQUEUE_H
#define ENGINE_RESOURCE_ERESLOADERMSGPRIQUEUE_H

#include "base/core/EThreadMutex.h"
#include "base/core/engine/dependencies/EAHeap.h"

class EFile;
class EResourceManager;

// What a read or write leaves for a caller that does not wait.
struct EResLoadCmdResult {
    bool mDone;    // 0x0
    int field_0x4; // 0x4  0 after a read or write
    u32 mSize;     // 0x8  the bytes moved
};

// Wii: EResLoadCmd, one job for the loader's thread. Wii keeps the same offsets.
struct EResLoadCmd {
    // Our names, from EResourceLoaderImpl::ProcessMessage and who sends them.
    enum Type {
        kNone = 0,
        kSignal = 1, // releases mSemaphore
        kTerminate = 2,
        kLoad = 3,
        kUnload = 4,
        kRead = 5,
        kWrite = 6,
        kCloseArchive = 7
    };

    int mType;                  // 0x00
    EResourceManager *mManager; // 0x04
    u32 mId;                    // 0x08
    EFile *mFile;               // 0x0C
    u32 mOffset;                // 0x10
    u32 mSize;                  // 0x14  the result too, for a caller that waits
    EResLoadCmdResult *mResult; // 0x18
    void *mBuffer;              // 0x1C  kSignal's semaphore; the constructor leaves it
    bool mWait;                 // 0x20  the sender waits and deletes the command
    int mPriority;              // 0x24
    u32 mSector;                // 0x28  where on the disc, -1 for unknown

    EResLoadCmd()
    {
        mType = kNone;
        mManager = 0;
        mId = 0;
        mFile = 0;
        mOffset = 0;
        mSize = 0;
        mResult = 0;
        mWait = true;
        mPriority = 1;
        mSector = 0xFFFFFFFF;
    }
};

// PS2 reaches the lock through a pointer (the calls are virtual).
static inline void LockQueue(EMutex *mutex) { mutex->Acquire(0xFFFFFFFF); }
static inline void UnlockQueue(EMutex *mutex) { mutex->Release(); }

// Wii: EResLoaderMsgPriQueue, the commands waiting for the loader's thread. One semaphore counts
// the free nodes and one the queued ones.
class EResLoaderMsgPriQueue {
public:
    struct Node {
        u32 mMessage; // 0x0  an EResLoadCmd *
        Node *mPrev;  // 0x4
        Node *mNext;  // 0x8
    };

    EMutex mMutex;     // 0x00
    ESemaphore mFree;  // 0x18  counts free nodes
    ESemaphore mQueued; // 0x2C  counts queued ones
    int mCapacity;     // 0x40  0 until Create has worked
    int mCount;        // 0x44
    bool mOwnsNodes;   // 0x48
    int mTotal;        // 0x4C  every command ever sent
    u32 mPeak;         // 0x50  the most there have been at once
    Node *mHead;       // 0x54  the newest
    Node *mCursor;     // 0x58  the next to receive; null for the oldest
    Node *mFreeNodes;  // 0x5C
    Node *mNodes;      // 0x60

    EResLoaderMsgPriQueue()
    {
        mCapacity = 0;
        mOwnsNodes = false;
        mTotal = 0;
        mPeak = 0;
        mHead = 0;
        mCursor = 0;
        mFreeNodes = 0;
        mNodes = 0;
        mCount = 0;
    }
    ~EResLoaderMsgPriQueue()
    {
        if (mCapacity)
            Destroy();
    }
    void Destroy(); // 0x4511D8
    // Its body, which the loader and the prefetcher inline.
    void DestroyInline()
    {
        mCapacity = 0;
        mFree.Destroy();
        mQueued.Destroy();
        if (mOwnsNodes) {
            MainHeap()->Free(mNodes);
            mNodes = 0;
            mOwnsNodes = false;
        }
    }
    // Our name: EResourceLoaderImpl::GetQueueStats's body.
    void GetStats(int &count, int &peak, int &total, int &capacity) const
    {
        count = mCount;
        peak = mPeak;
        total = mTotal;
        capacity = mCapacity;
    }
    bool CollapseDelRef(EResourceManager *manager, u32 id);
    bool IsInQueue(EResourceManager *manager, u32 id);

    bool Create(int capacity);                // 0x43E8B0
    bool Send(u32 message, bool wait);        // 0x43EA10
    bool Receive(u32 *message, bool wait);    // 0x43EB00
};

#endif
