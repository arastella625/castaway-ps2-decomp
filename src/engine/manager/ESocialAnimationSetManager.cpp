#include "engine/manager/EResourceManagerInline.h"
#include "engine/manager/ESocialAnimationSetManager.h"
#include "engine/resource/ERSocialAnimationSet.h"

// The destructor is the key function, so the vtable is emitted here.
ESocialAnimationSetManager::~ESocialAnimationSetManager()
{
}

EAHeap *ESocialAnimationSetManager::GetHeap()
{
    return AnimationHeap();
}

bool ESocialAnimationSetManager::CanCache(EResource *resource)
{
    return false;
}

EResource *ESocialAnimationSetManager::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    ERSocialAnimationSet *resource = new ERSocialAnimationSet;
    resource->field_0x8 = flags;
    resource->Load(file);
    return resource;
}
