#ifndef GAME_INTERACTOR_PHYSICS_H
#define GAME_INTERACTOR_PHYSICS_H

#include "common/types.h"

// Wii: Physics (game/unity), a moving point: the live cursors hold one. 0x30 bytes, from what
// follows it in RayInteractor and SimInteractor.
class Physics {
public:
    u32 pad_0x0[0xc];

    Physics();  // 0x34DC18
    ~Physics(); // 0x34DC58
};

#endif
