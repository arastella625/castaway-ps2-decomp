#ifndef COMMON_ERESOURCEMANAGER_H
#define COMMON_ERESOURCEMANAGER_H

#include "common/types.h"

// Wii: EResourceManager. Only what the decompiled code uses is declared so far.
class EResourceManager {
public:
    // Turns a resource name into its id. The meaning of the flag is unknown.
    static u32 CalcId(const char *name, bool a);
    // A virtual on Wii; PS2 calls it directly on g_soundeventman (TryPlaySound).
    void AddRefAsync(u32 id); // 0x4128A0
};

#endif
