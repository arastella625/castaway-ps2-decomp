#include "engine/manager/EResourceManagerInline.h"
#include "engine/manager/EAnimManager.h"
#include "engine/resource/EResourceAlloc.h"

// The destructor is the key function, so the vtable is emitted here.
EAnimManager::~EAnimManager()
{
}

EAHeap *EAnimManager::GetHeap()
{
    return AnimationHeap();
}

bool EAnimManager::CanCache(EResource *resource)
{
    return true;
}

EResource *EAnimManager::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    ERAnim *resource = new ERAnim;
    resource->field_0x8 = flags;
    resource->Load(file);
    return resource;
}
