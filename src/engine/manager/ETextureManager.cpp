#include "engine/manager/EResourceManagerInline.h"
#include "engine/manager/ETextureManager.h"
#include "engine/resource/EResourceAlloc.h"

// The destructor is the key function, so the vtable is emitted here.
ETextureManager::~ETextureManager()
{
}

EAHeap *ETextureManager::GetHeap()
{
    return TextureHeap();
}

bool ETextureManager::CanCache(EResource *resource)
{
    return true;
}

EResource *ETextureManager::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    ERTexture *resource = new ERTexture;
    resource->field_0x8 = flags;
    resource->Load(*file);
    return resource;
}
