#ifndef ENGINE_GRAPHICS_ELIGHTS_H
#define ENGINE_GRAPHICS_ELIGHTS_H

#include "common/types.h"

// Wii: ELights, a set of lights. ERC::Lights copies all of it and reads the two words at the end.
class ELights {
public:
    u8 pad_0x0[0xF0];
    int field_0xf0;
    int field_0xf4;
};
STATIC_ASSERT(ELights_size, sizeof(ELights) == 0xF8);

#endif
