#include "engine/manager/EResourceManagerInline.h"
#include "engine/manager/EShaderManager.h"
#include "engine/resource/EResourceAlloc.h"

// The destructor is the key function, so the vtable is emitted here.
EShaderManager::~EShaderManager()
{
}

EAHeap *EShaderManager::GetHeap()
{
    return ShaderHeap();
}

bool EShaderManager::CanCache(EResource *resource)
{
    return true;
}

EResource *EShaderManager::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    ERShader *resource = new ERShader;
    resource->field_0x8 = flags;
    resource->Load(*file);
    return resource;
}
