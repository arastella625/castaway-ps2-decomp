#include "engine/manager/EResourceManagerInline.h"
#include "engine/manager/EModelManager.h"
#include "engine/resource/EResourceAlloc.h"

// The destructor is the key function, so the vtable is emitted here.
EModelManager::~EModelManager()
{
}

EAHeap *EModelManager::GetHeap()
{
    return ModelHeap();
}

bool EModelManager::CanCache(EResource *resource)
{
    return true;
}

EResource *EModelManager::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    ERModel *resource = new ERModel;
    resource->field_0x8 = flags;
    resource->LoadModel(file);
    return resource;
}
