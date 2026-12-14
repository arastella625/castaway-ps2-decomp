#ifndef ENGINE_MANAGER_EANIMMANAGER_H
#define ENGINE_MANAGER_EANIMMANAGER_H

#pragma interface

#include "game/level/EResourceManager.h"

// Wii: EAnimManager (engine/manager), the resource manager for animations, and its one instance
// _animman.
// PS2 vtable 0x501C90.
class EAnimManager : public EResourceManager {
public:
    virtual ~EAnimManager();
    virtual EAHeap *GetHeap();
    virtual bool CanCache(EResource *resource);
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};

// 0x585560: the class's operator new allocates from it, as on Wii.
extern EAnimManager _animman;

#endif
