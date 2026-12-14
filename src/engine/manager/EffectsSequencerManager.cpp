#include "engine/manager/EResourceManagerInline.h"
#include "engine/manager/EffectsSequencerManager.h"
#include "engine/resource/REffectsSequencer.h"

// The destructor is the key function, so the vtable is emitted here.
EffectsSequencerManager::~EffectsSequencerManager()
{
}

EResource *EffectsSequencerManager::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    REffectsSequencer *resource = new REffectsSequencer;
    resource->field_0x8 = flags;
    resource->Load(file);
    return resource;
}
