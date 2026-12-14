#ifndef ENGINE_MANAGER_ESHADERMANAGER_H
#define ENGINE_MANAGER_ESHADERMANAGER_H

#pragma interface

#include "game/level/EResourceManager.h"

// Wii: EShaderManager, the resource manager for shaders, and its one instance _shaderman.
// The slots it overrides are declared.
// Calls on _shaderman are direct (the object's class is known), so PS2 calls
// EResourceManager's AddRefAsync (0x4128A0) where the Wii goes through the vtable.
// PS2 vtable 0x501848.
class EShaderManager : public EResourceManager {
public:
    virtual ~EShaderManager();
    virtual EAHeap *GetHeap();
    virtual bool CanCache(EResource *resource);
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};

// 0x58E710: StartScreenStartState's Startup and Shutdown use it where the Wii names
// _shaderman, and it follows _quickdataman (0x58D9B8) by about the Wii's distance.
extern EShaderManager _shaderman;

#endif
