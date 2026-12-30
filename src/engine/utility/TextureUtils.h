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
    static const u8 s_fullAlphaValue; // 0x505F4A  0x80, the PS2's opaque
    // Both inlined on PS2 (SkinCompositor), where the first byte is red and not alpha.
    static void ColorToArray32(u32 color, u8 *array)
    {
        array[0] = color & 0xff;
        array[1] = (color & 0xff00) >> 8;
        array[2] = (color & 0xff0000) >> 16;
        array[3] = (color & 0xff000000) >> 24;
    }
    // Wii's name; inlined on PS2.
    static u8 GetAlpha(u32 color) { return (color & 0xff000000) >> 24; }
    static void ArrayToColor32(const u8 *array, u32 *color)
    {
        *color = array[3] << 24 | array[2] << 16 | array[1] << 8 | array[0];
    }
    // The masks are for 16 bits, so blue and alpha come out as 0 (a slip of the game's).
    static void ColorToArray8(u8 color, u8 *array)
    {
        array[0] = color & 0xf;
        array[1] = (color & 0xf0) >> 2;
        array[2] = (color & 0xf00) >> 8;
        array[3] = (color & 0xf000) >> 12;
    }
    static void ArrayToColor8(const u8 *array, u8 *color)
    {
        *color = array[0] | array[1] << 2 | array[2] << 4 | array[3] << 6;
    }
    static void ColorToArray16(u16 color, u8 *array)
    {
        array[0] = color & 0xf;
        array[1] = (color & 0xf0) >> 4;
        array[2] = (color & 0xf00) >> 8;
        array[3] = (color & 0xf000) >> 12;
    }
    static void ArrayToColor16(const u8 *array, u16 *color)
    {
        *color = array[0] | array[1] << 4 | array[2] << 8 | array[3] << 12;
    }
    static bool LoadTexture(u32 id, ETexture *to, f32 *scale); // 0x45E2F0
    static ETexture *CreateTexture8(char *name, u16 height, u16 width, const u32 *palette); // 0x45E440
    static bool CopyTexture32To8(ETexture *from, ETexture *to);              // 0x45E5C8
    static bool CopyTexture8To32(ETexture *from, ETexture *to, f32 *scale);  // 0x45EA18
    static bool CopyTexture32To32(ETexture *from, ETexture *to, f32 *scale); // 0x45ECF8
    // Half the size each way; pixels of the clear colour stay clear.
    static bool CopyTexture32To32Half(ETexture *from, ETexture *to, u8 alpha, u32 clear); // 0x45F2F8
    static bool CopyTexture8To8(ETexture *from, ETexture *to);               // 0x45F040
    // Averages each 2 by 2 block; a pixel fainter than minAlpha becomes background.
    static void VerticalFlip(ETexture *texture);                             // 0x45F648
    static void MakeTextureSepiaTone(ETexture *texture);                     // 0x45F898
    static void ConvertColorArrayToSepia(const u8 *from, u8 *to);            // 0x464238
    static bool PrepareTextureForUpdateBegin(ETexture *texture);             // 0x4642F8
    static void PostUpdateEnd(ETexture *texture, bool swizzled);             // 0x464350
    static u32 BlendPixels32(u32 under, u32 over, bool mixAlpha);            // 0x464388
};

#endif
