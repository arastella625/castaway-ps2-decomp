#include "game/level/EResourceManager.h"
#include "game/simulator/core2/TreeStack.h"
#include "engine/resource/EResourceLoader.h"

// The class is declared in game/level/EResourceManager.h, where the generated trivial slots
// were first written; these are engine/manager code, as on Wii.

// Wii: the hook a resource's destructor calls. Empty on PS2.
void EResourceManager::ResourceDestructing(EResource *resource)
{
}

EAHeap *EResourceManager::GetHeap()
{
    return ResourceHeap();
}

int EResourceManager::MakeSpace()
{
    if (mFree.GetUnreferencedResourceCount()) {
        return mFree.MakeSpace(3);
    }
    return 0;
}

bool EResourceManager::FreeOverFlowUnreferencedResources()
{
    return mFree.MakeSpaceExceptInThisHeap(GetHeap(), 0x7FFFFF) != 0;
}

bool EResourceManager::FreeUnreferencedResources()
{
    return mFree.MakeSpace(0x7FFFFF) != 0;
}

u32 EResourceManager::GetUnreferencedResourceCount()
{
    return mFree.GetUnreferencedResourceCount();
}

void *EResourceManager::Alloc(unsigned long size, unsigned int alignment)
{
    return GetHeap()->MallocAlignedWrapper(size, alignment, 0, GetAllocationFlags());
}

void EResourceManager::Free(void *block)
{
    if (block) {
        GetHeap()->Free(block);
    }
}

// Wii: forgets every resource, the name and the loader's registration.
void EResourceManager::Shutdown()
{
    mMap.RemoveAll();
    mName.Empty();
    if (_pResLoader) {
        _pResLoader->RemoveManager(this);
    }
    CloseArchiveFile();
    field_0x44 = 0;
}

EResource *EResourceManager::AddRefAsync(const char *name)
{
    return addRef(CalcId(name, true), 0, 0, false);
}

EResource *EResourceManager::AddRefAsync(u32 id)
{
    return addRef(id, 0, 0, false);
}