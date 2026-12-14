#include "engine/manager/EResourceManagerInline.h"
#include "engine/manager/EBinaryManager.h"
#include "engine/resource/ERBinary.h"

// The destructor is the key function, so the vtable is emitted here.
EBinaryManager::~EBinaryManager()
{
}

EAHeap *EBinaryManager::GetHeap()
{
    return ResourceHeap();
}

EResource *EBinaryManager::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    ERBinary *resource = new ERBinary;
    resource->field_0x8 = flags;
    resource->Load(file, id);
    return resource;
}
