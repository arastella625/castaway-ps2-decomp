#include "engine/manager/EResourceManagerInline.h"
#include "engine/manager/EffectsEmitterManager.h"
#include "engine/resource/REffectsEmitter.h"

// The destructor is the key function, so the vtable is emitted here.
EffectsEmitterManager::~EffectsEmitterManager()
{
}

EResource *EffectsEmitterManager::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    REffectsEmitter *resource = new REffectsEmitter;
    resource->field_0x8 = flags;
    resource->Load(file);
    return resource;
}
