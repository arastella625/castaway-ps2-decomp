#include "engine/manager/FreeResourceManager.h"
#include "game/level/EResource.h"
#include "game/level/EResourceManager.h"

extern int g_skippedResources; // 0x49FE60, our name: only MakeSpaceExceptInThisHeap counts it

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

// Frees up to `size` unreferenced resources, 256 at most, and returns their size in all. One in
// `heap`, or not safe to delete, changes places with the last of the range, which shrinks.
int FreeResourceManager::MakeSpaceExceptInThisHeap(EAHeap *heap, int size)
{
    if (!mManagerMutex)
        return 0;
    EResource *resources[256];
    int i;
    mManagerMutex->Acquire(0xFFFFFFFF);
    mMutex.Acquire(0xFFFFFFFF);
    int count = mUnreferencedCount;
    if (size < count)
        count = size;
    if (count > 256)
        count = 256;
    for (i = 0; i < count; i++) {
        EResource *resource = mUnreferenced[i];
        if ((heap && heap->Contains(resource) == true) || !resource->IsSafeToDelete()) {
            EResource *skipped = mUnreferenced[i];
            resource = mUnreferenced[count - 1];
            mUnreferenced[count - 1] = skipped;
            mUnreferenced[i] = resource;
            g_skippedResources++;
            count--;
            i--;
        } else {
            resources[i] = resource;
            resource->mManager->mMap.Remove(resource->field_0x8);
        }
    }
    for (i = 0; i < (int)(mUnreferencedCount - count); i++)
        mUnreferenced[i] = mUnreferenced[i + count];
    mUnreferencedCount -= count;
    mManagerMutex->Release();
    mMutex.Release();
    int freed = 0;
    for (i = 0; i < count; i++) {
        freed += resources[i]->field_0x10_a + 1;
        resources[i]->SafeDelete();
    }
    return freed;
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
