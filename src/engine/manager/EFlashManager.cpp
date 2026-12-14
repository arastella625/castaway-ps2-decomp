#include "engine/manager/EResourceManagerInline.h"
#include "engine/manager/EFlashManager.h"
#include "engine/resource/EResourceAlloc.h"

// The destructor is the key function, so the vtable is emitted here.
EFlashManager::~EFlashManager()
{
}

EAHeap *EFlashManager::GetHeap()
{
    return FlashesHeap();
}

bool EFlashManager::CanCache(EResource *resource)
{
    return true;
}

EResource *EFlashManager::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    ERFlash *resource = new ERFlash;
    resource->field_0x8 = flags;
    resource->Load(file, id);
    return resource;
}
