#ifndef GAME_LEVEL_ELEVELMANAGER_H
#define GAME_LEVEL_ELEVELMANAGER_H

#include "game/level/EResourceManager.h"

// Wii: ELevelManager, the manager of the lots' levels. Only EResourceManager's functions are
// called on PS2 (EHouse's constructor). game/ui/targets/tsc5/CHouseSelectMap.cpp still has its
// own copy of this class from before this header.
class ELevelManager : public EResourceManager {
public:
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 a, u32 b);
};
extern ELevelManager _levelman; // 0x50ACA0

#endif
