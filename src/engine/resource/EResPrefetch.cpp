#include "engine/resource/EResPrefetch.h"
#include "engine/core/EApp.h"
#include "base/ngc/ESemaphore.h"
#include "game/level/EResourceManager.h"

static inline void ResetBody(EResPrefetch *prefetch)
{
    prefetch->mManager = 0;
    prefetch->mResourceID = 0;
    prefetch->mPosition = 0;
    prefetch->mStart = 0;
    prefetch->mSize = 0;
    prefetch->mWholeBlocks = 0;
    prefetch->mLastSize = 0;
    prefetch->mBlocksRead = 0;
    prefetch->mBuffer = 0;
    prefetch->mBufferStart = 0;
    prefetch->mProgress = 0;
    prefetch->mBusy = 0;
    _scratchBuffMan.ReleaseIfHeld(prefetch);
}

bool EResPrefetch::HasQueuedCommand()
{
    bool queued = false;
    if (!mBusy)
        queued = mQueue.GetCount() != 0;
    return queued;
}

void EResPrefetch::Reset()
{
    ResetBody(this);
}

EResPrefetch::~EResPrefetch()
{
    if (mStarted)
        mQueue.Destroy();
    EThread::Destroy();
}

void EResPrefetch::TerminateThread()
{
    EPrefetchMsg *command = new EPrefetchMsg;
    command->mType = 3;
    mQueue.Send((u32)command, true);
}

// Wii: size the blocks from the app, make the message queue, then start the thread. PS2 runs
// it at priority 0x60 where the Wii uses 0x17.
bool EResPrefetch::Init()
{
    mBufferSize = _scratchBuffMan.mSize;
    mBlockSize = _pApp->GetPrefetchBlockSize();
    mBlockCount = mBlockSize ? mBufferSize / mBlockSize : 0;
    if (!mQueue.Create(0x800))
        return 0;
    EThread *thread = this;
    thread->mName = "Resource Prefetcher";
    if (!thread->Create(0x60, 0x2000, 0))
        return 0;
    thread->Start();
    mStarted = 1;
    return 1;
}

void EResPrefetch::Shutdown()
{
    Flush();
    TerminateThread();
    mQueue.Destroy();
    EThread::Destroy();
    mStarted = 0;
}

void EResPrefetch::ScratchBufferCallback(void *buffer, int event)
{
    mBufferStart = buffer;
    mBlocksRead = 0;
    mBuffer = (u8 *)buffer;
}

void EResPrefetch::ScratchBufferReleased(EScratchBuffUser *user)
{
    ResetBody(this);
}

void EResPrefetch::Flush()
{
    if (!mBusy)
        return;
    ESemaphore done;
    done.Create(1, 0);
    EPrefetchMsg command;
    command.mType = 2;
    command.mResourceID = 0xFFFFFFFF;
    command.mDone = &done;
    command.mManager = 0;
    command.field_0x8 = 0;
    mQueue.Send((u32)&command, true);
    done.Acquire(0xFFFFFFFF);
    done.Destroy();
}

inline void EResPrefetch::DoBegin(EPrefetchMsg *message)
{
    if (mBufferSize) {
        _scratchBuffMan.TryAcquireBuffer(this, "../../common/engine/resource/e_resprefetch.cpp", 0xF8);
        mManager = message->mManager;
        mResourceID = message->mResourceID;
        mPosition = mStart = mManager->GetOffset(mResourceID);
        mSize = mManager->GetSize(mResourceID);
        mWholeBlocks = mSize / mBlockSize;
        mLastSize = mSize % mBlockSize;
        mBusy = true;
        mProgress = 0.0f;
    }
    delete message;
}

// A resource that doesn't fit is read until the buffer is full; one that does, to its end.
void EResPrefetch::LoadAnotherBlock()
{
    if (mSize > mBufferSize) {
        if (mBlocksRead < mBlockCount) {
            mManager->ReadData(mBuffer, mPosition, mBlockSize);
            mBuffer += mBlockSize;
            mPosition += mBlockSize;
            mBlocksRead++;
            mProgress = (f32)mBlocksRead / (f32)mBlockCount;
        }
        if (mBlocksRead == mBlockCount) {
            mBusy = false;
            mProgress = 1.0f;
        }
    } else if (mBlocksRead < mWholeBlocks) {
        mManager->ReadData(mBuffer, mPosition, mBlockSize);
        mBuffer += mBlockSize;
        mPosition += mBlockSize;
        mBlocksRead++;
        mProgress = (f32)mBlocksRead / (f32)mWholeBlocks;
        if (!mLastSize && mBlocksRead == mWholeBlocks) {
            mBusy = false;
            mProgress = 1.0f;
        }
    } else if (mLastSize) {
        mManager->ReadData(mBuffer, mPosition, mLastSize);
        mBuffer += mLastSize;
        mPosition += mLastSize;
        mBusy = false;
        mProgress = 1.0f;
    }
}

#ifdef NON_MATCHING
// Waits for a message only while there is nothing to read. Case 3 comes first in the game's code.
// Parked: tools/asm_filter.py refuses the short `while (mBusy)` loop, whose branch the compiler
// leaves outside .set noreorder. Let through in a scratch copy, all 122 words line up and one nop
// is left over inside that loop.
void EResPrefetch::Main()
{
    while (true) {
        u32 word = 0;
        if (mQueue.Receive(&word, !mBusy)) {
            EPrefetchMsg *message = (EPrefetchMsg *)word;
            switch (message->mType) {
            case 3:
                delete message;
                return;
            case 0: {
                ResetBody(this);
                ESemaphore *done = message->mDone;
                if (done->GetCount() < done->GetMaxCount())
                    done->ESemaphore::Release();
                break;
            }
            case 1:
                DoBegin(message);
                break;
            case 2: {
                while (mBusy)
                    LoadAnotherBlock();
                ESemaphore *done = message->mDone;
                if (done) {
                    if (done->GetCount() < done->GetMaxCount())
                        done->ESemaphore::Release();
                }
                break;
            }
            }
        } else {
            LoadAnotherBlock();
        }
    }
}
#endif
