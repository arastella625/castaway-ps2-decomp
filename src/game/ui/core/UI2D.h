#ifndef GAME_UI_CORE_UI2D_H
#define GAME_UI_CORE_UI2D_H

#include "common/types.h"

// Wii: UI2D, the singleton that lends the UI's 2D objects (icons) their shaders by name. Only
// what callers use is declared.
class UI2D {
public:
    // Return type from the Wii's UIObjectBase::Install2DObject, which returns its result.
    int InstallEntry(const char *name, u32 shader, const char *bank, int a); // 0x27A1D0
    void UnInstallAllEntries(const char *bank);                              // 0x27A488
};

#endif
