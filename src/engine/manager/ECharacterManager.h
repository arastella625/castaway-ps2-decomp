#ifndef ENGINE_MANAGER_ECHARACTERMANAGER_H
#define ENGINE_MANAGER_ECHARACTERMANAGER_H

#pragma interface

#include "game/level/EResourceManager.h"

// Wii: ECharacterManager (engine/manager), the resource manager for characters, and its one instance
// _characterman. Its Wii vtable overrides these; the vtable is not checked.
class ECharacterManager : public EResourceManager {
public:
    virtual ~ECharacterManager();
    virtual bool CanCache(EResource *resource);
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};

// 0x587D08: the class's operator new allocates from it, as on Wii.
extern ECharacterManager _characterman;

#endif
