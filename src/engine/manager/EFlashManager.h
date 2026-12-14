#ifndef ENGINE_MANAGER_EFLASHMANAGER_H
#define ENGINE_MANAGER_EFLASHMANAGER_H

#pragma interface

#include "game/level/EResourceManager.h"

// Wii: EFlashManager (engine/manager), the resource manager for Flash movies, and its one instance
// _flashman.
// PS2 vtable 0x5019E8.
class EFlashManager : public EResourceManager {
public:
    virtual ~EFlashManager();
    virtual EAHeap *GetHeap();
    virtual bool CanCache(EResource *resource);
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};

// 0x58A4D0: the class's operator new allocates from it, as on Wii.
extern EFlashManager _flashman;

#endif
