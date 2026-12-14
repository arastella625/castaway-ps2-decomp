#ifndef ENGINE_MANAGER_EFFECTSEMITTERMANAGER_H
#define ENGINE_MANAGER_EFFECTSEMITTERMANAGER_H

#pragma interface

#include "game/level/EResourceManager.h"

// Wii: EffectsEmitterManager (engine/manager), the resource manager for effect emitters. PS2 vtable 0x501DC8.
class EffectsEmitterManager : public EResourceManager {
public:
    virtual ~EffectsEmitterManager();
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};

#endif
