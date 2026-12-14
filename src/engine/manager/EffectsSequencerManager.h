#ifndef ENGINE_MANAGER_EFFECTSSEQUENCERMANAGER_H
#define ENGINE_MANAGER_EFFECTSSEQUENCERMANAGER_H

#pragma interface

#include "game/level/EResourceManager.h"

// Wii: EffectsSequencerManager (engine/manager), the resource manager for effect sequencers. PS2 vtable 0x501D60.
class EffectsSequencerManager : public EResourceManager {
public:
    virtual ~EffectsSequencerManager();
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};

#endif
