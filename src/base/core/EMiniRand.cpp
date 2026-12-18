#include "common/types.h"

extern u32 _urandseed; // 0x49FD10 (Wii name)

// Wii: SignedRndf, from -1 up to 1. The generator is the C library's old rand with another
// constant added.
f32 SignedRndf()
{
    _urandseed = _urandseed * 0x41C64E6F + 0x303B;
    return 2.0f * ((_urandseed >> 16 & 0x7FFF) / 32768.0f) - 1.0f;
}
