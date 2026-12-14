#ifndef ENGINE_UTILITY_EVIBRATE_H
#define ENGINE_UTILITY_EVIBRATE_H

#include "common/types.h"

// Wii: EVibrate, the controller rumble, kept at _globals +0x1C8 on both builds.
// Declarations only.
class EVibrate {
public:
    // Wii's name; TheSimsEnterMainMenuState::Reset calls it where the Wii does.
    void StopAllVibration(); // 0x463AF0
};

#endif
