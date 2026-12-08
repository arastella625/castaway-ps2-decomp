#ifndef GAME_ESIMSAPP_H
#define GAME_ESIMSAPP_H

#include "common/types.h"

// Wii: ESimsApp, the game's application object (game/unity on Wii). Only what is matched is
// declared; whether the two getters are static or virtual is not known (neither reads this).
class ESimsApp {
public:
    const char *GetAppName();      // 0x343368, "The Sims Castaway"
    const char *GetBuildVersion(); // 0x343E08
    // Wii's name. Keeps a neighbourhood file name ending in .ngh, and sets _globals+0x164 by
    // which island it is.
    void SetNghName(const char *name) const; // 0x343C38

    static char m_nameOfNgh[0x10]; // 0x5B7EC0
};

#endif
