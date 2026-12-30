#include "engine/utility/EFrameAllocGroup.h"

#pragma implementation "engine/utility/EFrameAllocGroup.h"

EFrameAllocGroup::~EFrameAllocGroup()
{
    if (!EGlobalManager::m_shutdownComplete)
        EGlobalManager::Shutdown();
}

void EFrameAllocGroup::ManagedShutdown()
{
    mGroups[0].DeallocateAll();
    mGroups[1].DeallocateAll();
}

void EFrameAllocGroup::Update()
{
    mCurrent = mCurrent == 0;
    mGroups[mCurrent].DeallocateAll();
}
