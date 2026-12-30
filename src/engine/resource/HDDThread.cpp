#include "common/HDDThread.h"
#include "base/core/EFileSystem.h"
#include "common/StringFunctions.h"

bool HDDThread::ArcIsCurrent(const char *name)
{
    return ArcIsCurrent(FindArc(name));
}

bool HDDThread::ArcIsCurrent(int index)
{
    if ((u32)index < 32) {
        return mArchives[index].IsCurrent();
    }
    return false;
}

// The thread only exists when the cache is in use.
void HDDThread::SetPriorityHigh()
{
    if (_eorFileSys.HDDInitialized() && _eorFileSys.HDDTmpInitialized())
        SetPriority(0x60);
}

void HDDThread::SetPriorityLow()
{
    if (_eorFileSys.HDDInitialized() && _eorFileSys.HDDTmpInitialized())
        SetPriority(0x62);
}
