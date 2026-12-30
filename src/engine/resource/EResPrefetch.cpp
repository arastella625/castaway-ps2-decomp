#include "engine/resource/EResPrefetch.h"
#include "engine/core/EApp.h"
#include "base/ngc/ESemaphore.h"

static inline void ResetBody(EResPrefetch *prefetch)
{
    prefetch->field_0xb4 = 0;
    prefetch->field_0xb8 = 0;
    prefetch->field_0xbc = 0;
    prefetch->field_0xc4 = 0;
    prefetch->field_0xc0 = 0;
    prefetch->field_0xc8 = 0;
    prefetch->field_0xcc = 0;
    prefetch->field_0xdc = 0;
    prefetch->mBuffer = 0;
    prefetch->field_0xe4 = 0;
    prefetch->field_0xe8 = 0;
    prefetch->field_0xec = 0;
    _scratchBuffMan.ReleaseIfHeld(prefetch);
}

bool EResPrefetch::HasQueuedCommand()
{
    bool queued = false;
    if (!field_0xec)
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
    EResPrefetchCommand *command = new EResPrefetchCommand;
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
    field_0xe4 = buffer;
    field_0xdc = 0;
    mBuffer = buffer;
}

void EResPrefetch::ScratchBufferReleased(EScratchBuffUser *user)
{
    ResetBody(this);
}

void EResPrefetch::Flush()
{
    if (!field_0xec)
        return;
    ESemaphore done;
    done.Create(1, 0);
    EResPrefetchCommand command;
    command.mType = 2;
    command.field_0x4 = 0xFFFFFFFF;
    command.mDone = &done;
    command.field_0xc = 0;
    command.field_0x8 = 0;
    mQueue.Send((u32)&command, true);
    done.Acquire(0xFFFFFFFF);
    done.Destroy();
}
