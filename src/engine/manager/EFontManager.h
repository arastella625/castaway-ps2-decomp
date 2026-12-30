#ifndef ENGINE_MANAGER_EFONTMANAGER_H
#define ENGINE_MANAGER_EFONTMANAGER_H

#pragma interface

#include "game/level/EResourceManager.h"

class ERFont;

// Wii: EFontManager (engine/manager), the resource manager for fonts. PS2 vtable 0x501980.
class EFontManager : public EResourceManager {
public:
    // Wii has it too (AddRef__12EFontManagerFUiP5EFilei), a jump to the base's. HUDTarget's
    // constructor matches only with an inline function here.
    ERFont *AddRef(u32 id, EFile *file, int a)
    {
        return (ERFont *)EResourceManager::AddRef(id, file, a);
    }

    virtual ~EFontManager();
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};

extern EFontManager _fontman; // 0x58B208

#endif
