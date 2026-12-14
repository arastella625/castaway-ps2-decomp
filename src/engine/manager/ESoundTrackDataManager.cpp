#include "engine/manager/EResourceManagerInline.h"
#include "engine/manager/ESoundTrackDataManager.h"
#include "engine/resource/ERSoundTrackData.h"

// The destructor is the key function, so the vtable is emitted here.
ESoundTrackDataManager::~ESoundTrackDataManager()
{
}

bool ESoundTrackDataManager::CanCache(EResource *resource)
{
    return true;
}

EResource *ESoundTrackDataManager::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    ERSoundTrackData *resource = new ERSoundTrackData;
    resource->field_0x8 = flags;
    resource->Load(file);
    return resource;
}
