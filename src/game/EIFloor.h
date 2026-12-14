#ifndef GAME_EIFLOOR_H
#define GAME_EIFLOOR_H

#include "engine/graphics/EInstance.h"

// Wii: EIFloor, the floor's render instance (game/unity on Wii). Only what is matched is
// declared; GetInstName is probably a virtual of EInstance, which is not laid out yet.
class EIFloor {
public:
    const char *GetInstName(EInstance::InstType &type); // 0x34BED0
};

#endif
