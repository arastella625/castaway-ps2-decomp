#ifndef ENGINE_MANAGER_EBINARYMANAGER_H
#define ENGINE_MANAGER_EBINARYMANAGER_H

#pragma interface

#include "game/level/EResourceManager.h"

// Wii: EBinaryManager (engine/manager), the resource manager for binary blobs. PS2 vtable 0x501BC0.
class EBinaryManager : public EResourceManager {
public:
    virtual ~EBinaryManager();
    virtual EAHeap *GetHeap();
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};

extern EBinaryManager _binaryman; // 0x586FD0

#endif
