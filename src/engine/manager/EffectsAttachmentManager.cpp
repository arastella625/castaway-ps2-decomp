#include "engine/manager/EResourceManagerInline.h"
#include "engine/manager/EffectsAttachmentManager.h"
#include "engine/resource/REffectsAttachment.h"

// The destructor is the key function, so the vtable is emitted here.
EffectsAttachmentManager::~EffectsAttachmentManager()
{
}

EAHeap *EffectsAttachmentManager::GetHeap()
{
    return ResourceHeap();
}

bool EffectsAttachmentManager::CanCache(EResource *resource)
{
    return true;
}

EResource *EffectsAttachmentManager::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    REffectsAttachment *resource = new REffectsAttachment;
    resource->field_0x8 = flags;
    resource->Load(file);
    return resource;
}
