#include "engine/manager/EAudioSampleManager.h"

// The base's Init only passes the name on.
void EAudioSampleManager::Init(const char *name)
{
    EResourceManager::Init(name);
}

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

EAudioSampleManager::~EAudioSampleManager()
{
}

bool EAudioSampleManager::CanCache(EResource *resource)
{
    return true;
}

int EAudioSampleManager::EstimateSampleLength(u32 id)
{
    return -1;
}
