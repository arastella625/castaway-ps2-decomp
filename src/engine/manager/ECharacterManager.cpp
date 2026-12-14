#include "engine/manager/EResourceManagerInline.h"
#include "engine/manager/ECharacterManager.h"
#include "engine/resource/EResourceAlloc.h"

// The destructor is the key function, so the vtable is emitted here.
ECharacterManager::~ECharacterManager()
{
}

bool ECharacterManager::CanCache(EResource *resource)
{
    return true;
}

EResource *ECharacterManager::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    ERCharacter *character = new ERCharacter;
    character->field_0x8 = flags;
    character->Load(*file);
    return character;
}
