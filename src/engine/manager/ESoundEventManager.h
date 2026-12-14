#ifndef ENGINE_MANAGER_ESOUNDEVENTMANAGER_H
#define ENGINE_MANAGER_ESOUNDEVENTMANAGER_H

#pragma interface

#include "game/level/EResourceManager.h"

// Wii: ESoundEventManager (engine/manager), the resource manager for sound events. Its Wii
// vtable overrides these four; the rest are EResourceManager's. Declared so that
// g_soundeventman can have its real type: GCC 2.95 refuses a variable of the abstract base.
class ESoundEventManager : public EResourceManager {
public:
    virtual ~ESoundEventManager();
    virtual EAHeap *GetHeap();
    virtual bool CanCache(EResource *resource);
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};

// 0x590180: ERSoundEvent's operator new allocates from it (also declared in SoundPlayer.h).
extern ESoundEventManager g_soundeventman;

#endif
