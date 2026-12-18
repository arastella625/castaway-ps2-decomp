#include "engine/resource/EResPrefetch.h"
#include "engine/core/EApp.h"
#include "base/core/engine/dependencies/EAHeap.h"

// Wii: a user that already holds the buffer is told it lost it (0), any holder that another
// takes it (2), and the new user that it has it (1).
void EScratchBuffMan::TryAcquireBuffer(EScratchBuffUser *user, const char *name, int size)
{
    if (user == mUser)
        user->ScratchBufferCallback(mBuffer, 0);
    if (mUser)
        user->ScratchBufferCallback(0, 2);
    mName = name;
    mRequested = size;
    mUser = user;
    user->ScratchBufferCallback(mBuffer, 1);
}

bool EScratchBuffMan::ReleaseBuffer(EScratchBuffUser *user)
{
    mUser->ScratchBufferReleased(user);
    mUser = 0;
    mName = 0;
    mRequested = 0;
    return true;
}

void EScratchBuffMan::Init()
{
    if (!mBuffer) {
        mSize = _pApp->GetScratchBuffSize();
        if (mSize)
            mBuffer = MainHeap()->MallocAlignedWrapper(mSize, 16, 0, 0);
    }
}
