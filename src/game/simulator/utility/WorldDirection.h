#ifndef GAME_SIMULATOR_UTILITY_WORLDDIRECTION_H
#define GAME_SIMULATOR_UTILITY_WORLDDIRECTION_H

#include "common/EVec3.h"
#include "common/types.h"

// An object's direction, 0 to 7 in eighths of a turn, and the unit vector it faces in the world.
// 0 is +y, 2 is -x, 4 is -y and 6 is +x.
s16 GetObjectDirectionFromWorldDirectionVector(const EVec3 &vector); // 0x25FE40
EVec3 GetWorldDirectionVectorFromObjectDirection(s16 direction);     // 0x25FF70

#endif
