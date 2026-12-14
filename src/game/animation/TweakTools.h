#ifndef GAME_ANIMATION_TWEAKTOOLS_H
#define GAME_ANIMATION_TWEAKTOOLS_H

#include "common/types.h"

// Wii: the debug tweak tools' tuning values, static members that the game reads where they are.
// On PS2 they are initialised data in the same order as the Wii's (PS2 = Wii's address mapped
// by the neighbours that match). Only what decompiled code reads is declared.
class DirectControlTweakTool {
public:
    static f32 kFreeMoveRunVelocity;     // 0x4A78D4  60.8
    static f32 kFreeMoveWalkVelocity;    // 0x4A78D8  28.8
    static f32 kRoutingSidestepVelocity; // 0x4A78E4  24.0
};

class MiscTweakTool {
public:
    static f32 kSimMoveWalkVelocity;     // 0x4A7928  28.8
    static f32 kSimMoveRunVelocity;      // 0x4A792C  60.8
};

#endif
