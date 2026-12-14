#ifndef ENGINE_GRAPHICS_EDL_H
#define ENGINE_GRAPHICS_EDL_H

#include "common/types.h"

// Wii: EDL, a display list. EGraphics::FreeDL deletes one through the virtual destructor it
// finds at +0x70, so the vptr follows 0x70 bytes of data. Nothing else is placed yet.
class EDL {
public:
    u8 pad_0x0[0x70];

    virtual ~EDL();
};

#endif
