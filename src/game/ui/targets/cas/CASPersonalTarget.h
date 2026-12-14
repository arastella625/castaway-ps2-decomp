#ifndef GAME_UI_TARGETS_CAS_CASPERSONALTARGET_H
#define GAME_UI_TARGETS_CAS_CASPERSONALTARGET_H

#include "common/types.h"

// Wii: CASPersonalTarget, Create-a-Sim's personality screen. Only the one function matched so
// far is declared; the base classes and layout are not proved on PS2.
class CASPersonalTarget {
public:
    // The personality trait a Flash name stands for: Sloppy 0, Neat 1, Shy 2, Outgoing 3,
    // Lazy 4, Active 5, Serious 6, Playful 7, Grouchy 8, Nice 9; anything else is 5.
    int ConvertFromPersonalityTextToEnum(const char *text); // 0x28F460
};

#endif
