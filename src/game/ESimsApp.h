#ifndef GAME_ESIMSAPP_H
#define GAME_ESIMSAPP_H

#include "common/types.h"

// Wii: ESimsApp, the game's application object (game/unity on Wii). Only what is matched is
// declared; whether the two getters are static or virtual is not known (neither reads this).
class ESimsApp {
public:
    const char *GetAppName();      // 0x343368, "The Sims Castaway"
    const char *GetBuildVersion(); // 0x343E08
};

#endif
