#ifndef ENGINE_UTILITY_TEXTUREUTILS_H
#define ENGINE_UTILITY_TEXTUREUTILS_H

#include "common/types.h"

class ETexture;

// Wii: TextureUtils, copies between textures. Only what SkinCompositor calls is declared.
class TextureUtils {
public:
    // Both inlined on PS2, where the first byte is red and not alpha.
    static void ColorToArray32(u32 color, u8 *array)
    {
        array[0] = color & 0xff;
        array[1] = (color & 0xff00) >> 8;
        array[2] = (color & 0xff0000) >> 16;
        array[3] = (color & 0xff000000) >> 24;
    }
    static void ArrayToColor32(const u8 *array, u32 *color)
    {
        *color = array[3] << 24 | array[2] << 16 | array[1] << 8 | array[0];
    }
    static void CopyTexture32To8(ETexture *from, ETexture *to);               // 0x45E5C8
    static void CopyTexture32To32(ETexture *from, ETexture *to, f32 *scale);  // 0x45ECF8
};

#endif
