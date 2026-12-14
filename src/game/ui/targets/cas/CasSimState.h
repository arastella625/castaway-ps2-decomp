#ifndef GAME_UI_TARGETS_CAS_CASSIMSTATE_H
#define GAME_UI_TARGETS_CAS_CASSIMSTATE_H

#include "common/types.h"

class CasSimDescription;

// Wii: CasSimState, one family slot's Sim in Create-a-Sim. Only the getter the UI targets
// call is declared; PS2 keeps it out of line (0x145410, the word at +8). The declaration
// lives here until the class gets its own header in game/cas. Names ours.
class CasSimState {
public:
    u8 pad_0x0[0x8];
    CasSimDescription *mSimDescription; // 0x08

    CasSimDescription *GetSimDescription(); // 0x145410
};

#endif
