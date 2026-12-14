#ifndef ENGINE_MANAGER_EMODELMANAGER_H
#define ENGINE_MANAGER_EMODELMANAGER_H

#pragma interface

#include "game/level/EResourceManager.h"

// Wii: EModelManager (engine/manager), the resource manager for models. PS2 vtable 0x501918.
class EModelManager : public EResourceManager {
public:
    virtual ~EModelManager();
    virtual EAHeap *GetHeap();
    virtual bool CanCache(EResource *resource);
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};

// 0x58BF40: ESim::InitServiceNPC adds a reference to the NPC's model through it, where the
// Wii's does with _modelman.
extern EModelManager _modelman;

#endif
