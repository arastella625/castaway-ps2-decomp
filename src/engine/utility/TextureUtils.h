#ifndef ENGINE_UTILITY_TEXTUREUTILS_H
#define ENGINE_UTILITY_TEXTUREUTILS_H

#include "common/types.h"

// The game's own memcpy (0x463750), inlined.
inline void *CopyWordsOrBytes(void *to, const void *from, u32 count)
{
    if (count) {
        if ((((u32)to | (u32)from | count) & 3) == 0) {
            u32 *t = (u32 *)to;
            const u32 *f = (const u32 *)from;
            count >>= 2;
            do {
                *t++ = *f++;
            } while (--count);
        } else {
            u8 *t = (u8 *)to;
            const u8 *f = (const u8 *)from;
            do {
                *t++ = *f++;
            } while (--count);
        }
    }
    return to;
}

class ETexture;

// Wii: TextureUtils (engine/utility), helpers that copy and recolour textures on the CPU.
class TextureUtils {
public:
    // Both inlined on PS2 (SkinCompositor), where the first byte is red and not alpha.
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
    static bool LoadTexture(u32 id, ETexture *to, f32 *scale); // 0x45E2F0
    static ETexture *CreateTexture8(char *name, u16 height, u16 width, const u32 *palette); // 0x45E440
    static bool CopyTexture32To8(ETexture *from, ETexture *to);              // 0x45E5C8
    static bool CopyTexture8To32(ETexture *from, ETexture *to, f32 *scale);  // 0x45EA18
    static bool CopyTexture32To32(ETexture *from, ETexture *to, f32 *scale); // 0x45ECF8
    static bool CopyTexture8To8(ETexture *from, ETexture *to);               // 0x45F040
    static void ConvertColorArrayToSepia(const u8 *from, u8 *to);            // 0x464238
    static bool PrepareTextureForUpdateBegin(ETexture *texture);             // 0x4642F8
    static void PostUpdateEnd(ETexture *texture, bool swizzled);             // 0x464350
    static u32 BlendPixels32(u32 under, u32 over, bool mixAlpha);            // 0x464388
};

#endif
