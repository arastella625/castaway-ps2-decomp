#include "engine/manager/EAudioSampleManager.h"

EAHeap *EAudioSampleManager::GetHeap()
{
    return AudioHeap();
}

// Wii: as EResourceManager::MakeSpace, with a larger request.
int EAudioSampleManager::MakeSpace()
{
    if (mFree.GetUnreferencedResourceCount()) {
        return mFree.MakeSpace(0x19);
    }
    return 0;
}
