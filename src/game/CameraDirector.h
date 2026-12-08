#ifndef GAME_CAMERADIRECTOR_H
#define GAME_CAMERADIRECTOR_H

#include "common/types.h"

// Wii: CameraDirector, the in-game camera (game/unity on Wii); _globals + 0x1D0 holds the one
// instance. Only what decompiled code calls is declared. cXObjectPrims.cpp has its own view of
// the class, with the state word IsInControl reads.
class CameraDirector {
public:
    // 0x346220: the same body as the Wii's (Enable, EnableControls, then three EMat4::Id at
    // +0x140, +0x100 and +0x80), and LiveModeChangeHouseStateMachine::Reset calls it through
    // _globals + 0x1D0 where the Wii calls Reset.
    void Reset();
};

#endif
