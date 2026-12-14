#ifndef ENGINE_GRAPHICS_ERFONT_H
#define ENGINE_GRAPHICS_ERFONT_H

#include "common/types.h"
#include "common/EVec2.h"
#include "common/EVec4.h"

class ERC;

// Wii: the font's horizontal and vertical alignment. Values not mapped yet: GameData::
// CopyrightDraw passes 2 and 0.
enum EFontAlignX {};
enum EFontAlignY {};

// Wii: ERFont, a loaded font. Only what GameData::CopyrightDraw uses is declared.
class ERFont {
public:
    u8 pad_0x0[0x60];
    EVec4 mColor; // 0x60  Wii: SetColor, inlined on PS2

    void SetColor(const EVec4 &color) { mColor = color; }
    void SetSize(f32 width, f32 height, bool a); // 0x440560  Wii's name
    void Select(ERC *erc);                       // 0x4537F8  Wii's name
    // Wii's name and argument types; the two floats are a scale (1.0) and an alpha.
    void DrawDs(ERC *erc, const u16 *text, const EVec2 &pos, EFontAlignX alignX,
                EFontAlignY alignY, EVec2 *size, f32 scale, f32 alpha, bool a); // 0x442670
};

extern const EVec4 _WHITE; // 0x515230

#endif
