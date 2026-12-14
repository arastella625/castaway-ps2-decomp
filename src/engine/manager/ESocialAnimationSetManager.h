#ifndef ENGINE_MANAGER_ESOCIALANIMATIONSETMANAGER_H
#define ENGINE_MANAGER_ESOCIALANIMATIONSETMANAGER_H

#pragma interface

#include "game/level/EResourceManager.h"

// Wii: ESocialAnimationSetManager (engine/manager), the resource manager for social animation sets. PS2 vtable 0x5016A8.
class ESocialAnimationSetManager : public EResourceManager {
public:
    virtual ~ESocialAnimationSetManager();
    virtual EAHeap *GetHeap();
    virtual bool CanCache(EResource *resource);
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};

#endif
