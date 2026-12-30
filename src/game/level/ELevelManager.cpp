#include "game/level/ELevelManager.h"
#include "game/level/ERLevel.h"

EResource *ELevelManager::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    return ERLevel::AllocAndLoadLevel(*file);
}
