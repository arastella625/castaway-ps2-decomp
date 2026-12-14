#include "engine/resource/EResPrefetch.h"
#include "engine/core/EApp.h"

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
