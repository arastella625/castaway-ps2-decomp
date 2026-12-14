#ifndef ENGINE_MANAGER_ETEXTUREMANAGER_H
#define ENGINE_MANAGER_ETEXTUREMANAGER_H

#pragma interface

#include "game/level/EResourceManager.h"

// Wii: ETextureManager (engine/manager), the resource manager for textures, and its one
// instance _textureman. PS2 vtable 0x5018B0.
class ETextureManager : public EResourceManager {
public:
    virtual ~ETextureManager();
    virtual EAHeap *GetHeap();
    virtual bool CanCache(EResource *resource);
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};

// 0x591BF0: ERTexture's destructor frees the texture through it (EResourceManager::Free),
// as the Wii's ERTexture::operator delete does with _textureman.
extern ETextureManager _textureman;

#endif
