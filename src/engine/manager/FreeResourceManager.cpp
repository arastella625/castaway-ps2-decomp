#include "engine/manager/FreeResourceManager.h"
#include "game/level/EResource.h"

FreeResourceManager::FreeResourceManager(EThreadMutex *mutex)
{
    mManagerMutex = mutex;
    mMaxUnreferenced = 800;
    mUnreferencedCount = 0;
}

u32 FreeResourceManager::GetUnreferencedResourceCount()
{
    return mUnreferencedCount;
}

int FreeResourceManager::MakeSpace(int size)
{
    return MakeSpaceExceptInThisHeap(0, size);
}

// A full list frees five entries and tries again; if it is still full, the resource is
// deleted at once.
void FreeResourceManager::AddItem(EResource *resource)
{
    if (mManagerMutex) {
        mMutex.Acquire(0xFFFFFFFF);
        if (mUnreferencedCount == mMaxUnreferenced) {
            mMutex.Release();
            MakeSpace(5);
            mMutex.Acquire(0xFFFFFFFF);
            if (mUnreferencedCount == mMaxUnreferenced) {
                mMutex.Release();
                resource->SafeDelete();
                return;
            }
        }
        mUnreferenced[mUnreferencedCount] = resource;
        mUnreferencedCount++;
        mMutex.Release();
    }
}

bool FreeResourceManager::RemoveItem(EResource *resource)
{
    int i;
    mMutex.Acquire(0xFFFFFFFF);
    for (i = 0; i < (int)mUnreferencedCount; i++) {
        if (mUnreferenced[i] == resource)
            break;
    }
    if (i >= (int)mUnreferencedCount) {
        mMutex.Release();
        return false;
    }
    for (; i < (int)mUnreferencedCount - 1; i++)
        mUnreferenced[i] = mUnreferenced[i + 1];
    mUnreferencedCount--;
    mMutex.Release();
    return true;
}
