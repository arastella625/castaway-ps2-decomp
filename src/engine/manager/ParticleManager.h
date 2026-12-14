#ifndef ENGINE_MANAGER_PARTICLEMANAGER_H
#define ENGINE_MANAGER_PARTICLEMANAGER_H

#pragma interface

#include "game/level/EResourceManager.h"

// Wii: ParticleManager (engine/manager), the resource manager for particle effects, and its one instance
// _particleman. Its Wii vtable overrides these; the vtable is not checked.
class ParticleManager : public EResourceManager {
public:
    virtual ~ParticleManager();
    virtual bool CanCache(EResource *resource);
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};

// 0x592928: the class's operator new allocates from it, as on Wii.
extern ParticleManager _particleman;

#endif
