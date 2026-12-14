#ifndef ENGINE_MANAGER_EAMBIENTSCOREMANAGER_H
#define ENGINE_MANAGER_EAMBIENTSCOREMANAGER_H

#pragma interface

#include "game/level/EResourceManager.h"

// Wii: EAmbientScoreManager (engine/manager), the resource manager for ambient scores. PS2 vtable 0x501CF8.
class EAmbientScoreManager : public EResourceManager {
public:
    virtual ~EAmbientScoreManager();
    virtual EAHeap *GetHeap();
    virtual bool CanCache(EResource *resource);
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};

#endif
