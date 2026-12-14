#ifndef GAME_CAS_SKINCOMPOSITOR_H
#define GAME_CAS_SKINCOMPOSITOR_H

#include "common/types.h"

class ETexture;

// Wii: SkinCompositor, which builds a Sim's skin texture in a square scratch texture and a
// byte buffer of the same size. Only what InitScratchpadTextures uses is declared.
class SkinCompositor {
public:
    ETexture *mTexture;   // 0x00  made once, by InitScratchpadTextures
    u32 field_0x4;        // 0x04
    u8 *mBuffer;          // 0x08  size * size bytes

    void Reset(u16 size);                  // 0x136350  Wii's name
    void InitScratchpadTextures(u16 size); // 0x1473F0
};

#endif
