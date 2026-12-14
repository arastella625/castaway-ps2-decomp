#ifndef GAME_ANIMATION_EANIMMANAGER_H
#define GAME_ANIMATION_EANIMMANAGER_H

#pragma interface

#include "game/level/EResourceManager.h"

// Wii: EAnimManager (engine), the resource manager for animations. Its vtable is not checked;
// it overrides at least the loader, which the base leaves abstract.
class EAnimManager : public EResourceManager {
public:
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};

extern EAnimManager _animman; // 0x585560

#endif
