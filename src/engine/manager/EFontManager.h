#ifndef ENGINE_MANAGER_EFONTMANAGER_H
#define ENGINE_MANAGER_EFONTMANAGER_H

#pragma interface

#include "game/level/EResourceManager.h"

// Wii: EFontManager (engine/manager), the resource manager for fonts. PS2 vtable 0x501980.
class EFontManager : public EResourceManager {
public:
    virtual ~EFontManager();
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};

extern EFontManager _fontman; // 0x58B208

#endif
