#ifndef ENGINE_MANAGER_EMODELMANAGER_H
#define ENGINE_MANAGER_EMODELMANAGER_H

#pragma interface

#include "game/level/EResourceManager.h"

// Wii: EModelManager (engine/manager), the resource manager for models. Its vtable is not
// checked; it overrides at least the loader, which the base leaves abstract.
class EModelManager : public EResourceManager {
public:
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};

// 0x58BF40: ESim::InitServiceNPC adds a reference to the NPC's model through it, where the
// Wii's does with _modelman.
extern EModelManager _modelman;

#endif
