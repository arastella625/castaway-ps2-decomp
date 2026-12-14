#include "engine/manager/FreeResourceManager.h"

u32 FreeResourceManager::GetUnreferencedResourceCount()
{
    return mUnreferencedCount;
}

int FreeResourceManager::MakeSpace(int size)
{
    return MakeSpaceExceptInThisHeap(0, size);
}
