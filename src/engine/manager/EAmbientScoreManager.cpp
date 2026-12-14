#include "engine/manager/EResourceManagerInline.h"
#include "engine/manager/EAmbientScoreManager.h"
#include "engine/resource/ERAmbientScore.h"

// The destructor is the key function, so the vtable is emitted here.
EAmbientScoreManager::~EAmbientScoreManager()
{
}

EAHeap *EAmbientScoreManager::GetHeap()
{
    return AudioHeap();
}

bool EAmbientScoreManager::CanCache(EResource *resource)
{
    return true;
}

EResource *EAmbientScoreManager::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    ERAmbientScore *resource = new ERAmbientScore;
    resource->field_0x8 = flags;
    resource->Load(file, 0);
    return resource;
}
