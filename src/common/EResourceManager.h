#ifndef COMMON_ERESOURCEMANAGER_H
#define COMMON_ERESOURCEMANAGER_H

#include "common/types.h"

// Wii: EResourceManager, the same class game/level/EResourceManager.h declares in full (the
// same CalcId and AddRefAsync addresses). This subset stays separate for now because
// game/simulator/core/SoundPlayer.h declares `extern EResourceManager g_soundeventman`, and
// GCC 2.95 refuses a variable of the full class, which is abstract (slot 11). The Wii type
// of that object is ESoundEventManager; once SoundPlayer.h declares it so, this file can
// include game/level/EResourceManager.h instead.
class EResourceManager {
public:
    // Turns a resource name into its id. The meaning of the flag is unknown.
    static u32 CalcId(const char *name, bool a);
    // A virtual on Wii; PS2 calls it directly on g_soundeventman (TryPlaySound).
    void AddRefAsync(u32 id); // 0x4128A0
};

#endif
