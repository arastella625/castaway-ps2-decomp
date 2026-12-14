#ifndef ENGINE_MANAGER_EFFECTSATTACHMENTMANAGER_H
#define ENGINE_MANAGER_EFFECTSATTACHMENTMANAGER_H

#pragma interface

#include "game/level/EResourceManager.h"

// Wii: EffectsAttachmentManager (engine/manager), the resource manager for effect attachments. PS2 vtable 0x501E30.
class EffectsAttachmentManager : public EResourceManager {
public:
    virtual ~EffectsAttachmentManager();
    virtual EAHeap *GetHeap();
    virtual bool CanCache(EResource *resource);
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};

#endif
