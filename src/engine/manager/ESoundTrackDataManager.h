#ifndef ENGINE_MANAGER_ESOUNDTRACKDATAMANAGER_H
#define ENGINE_MANAGER_ESOUNDTRACKDATAMANAGER_H

#pragma interface

#include "game/level/EResourceManager.h"

// Wii: ESoundTrackDataManager (engine/manager), the resource manager for sound track data. PS2 vtable 0x501640.
class ESoundTrackDataManager : public EResourceManager {
public:
    virtual ~ESoundTrackDataManager();
    virtual bool CanCache(EResource *resource);
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};

extern ESoundTrackDataManager g_soundtrackdataman; // 0x590EB8

#endif
