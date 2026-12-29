#ifndef ENGINE_GRAPHICS_EPS2TEXTURESTATE_H
#define ENGINE_GRAPHICS_EPS2TEXTURESTATE_H

#include "common/types.h"

// What the PS2 build keeps of the hardware's texture stages, 0xA0 bytes for each. Only what
// EWindow::Select calls. The names are ours: nothing in the game or on the Wii names it.
class EPS2TextureState {
public:
    u8 pad_0x0[0x5F4];
    f32 mScreenshotBias; // 0x5F4  added to every stage's level-of-detail bias

    // A screenshot drawn in tiles is that many times larger, so its mip levels move down as well.
    void SetScreenshotScale(f32 scale); // 0x434DF0
};

extern EPS2TextureState gTextureState; // 0x595450

#endif
