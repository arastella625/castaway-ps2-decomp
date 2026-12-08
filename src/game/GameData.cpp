#include "game/GameData.h"
#include "common/EGlobal.h"
#include "common/ERQuickdata.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ERFont.h"

// Wii's body without the Nintendo licence line it draws below.
void GameData::CopyrightDraw(ERC *erc)
{
    if (mCopyrightAlpha > 0.0f) {
        ERFont *font = _globals.mFont;
        if (font) {
            font->SetColor(_WHITE);
            font->SetSize(12.0f, 1.0f, true);
            font->Select(erc);
            font->DrawDs(erc, _globals.GetNewUIString("copyright_string", 0), EVec2(0.5f, 0.875f),
                         (EFontAlignX)2, (EFontAlignY)0, 0, 1.0f, mCopyrightAlpha, true);
        }
    }
}

// The shader id of the Sims 2 logo for each language. The cases are in the Wii's order, which
// sets the order of the return blocks.
u32 GameData::GetLocalizedSims2Logo() const
{
    switch (_quickdataman.GetCurrentLanguage()) {
    case 6:
        return 0x898E3E18;
    case 2:
        return 0xAFFB5C43;
    case 3:
        return 0x28693725;
    case 5:
        return 0x804D9B43;
    case 10:
        return 0x911F4E51;
    case 9:
        return 0xDD57E420;
    case 15:
        return 0x31E05739;
    case 8:
        return 0xC861C99D;
    case 13:
        return 0xCBEF6A5A;
    case 4:
        return 0xF59078E1;
    case 0:
    case 20:
    default:
        return 0xA5C4DE6B;
    }
}

u32 GameData::GetLocalizedEAMovie() const
{
    switch (_quickdataman.GetCurrentLanguage()) {
    case 2:
        return 0x6FE48C50;
    case 3:
        return 0xBF28C91E;
    case 4:
        return 0x011F35AA;
    case 5:
        return 0xB65F0B68;
    case 6:
        return 0xC3B67B71;
    case 10:
        return 0xE58145BC;
    case 7:
        return 0xD96CAF0C;
    case 8:
        return 0x283B9ECB;
    case 9:
        return 0xC43B6A81;
    case 13:
        return 0xBF28C91E;
    case 15:
        return 0xBF28C91E;
    case 20:
        return 0xBF28C91E;
    case 0:
    default:
        if (_iVideoMode == 1)
            return 0xBF28C91E;
        return 0xD5AEC993;
    }
}

// Wii: the two set the same colour on both platforms.
void GameData::SetBlackGraphicsBackgroundColor() const
{
    _pGfx->SetBackgroundColor(EVec3(0.0f), 0xFF, true);
}

void GameData::SetUglyGraphicsBackgroundColor() const
{
    _pGfx->SetBackgroundColor(EVec3(0.0f), 0xFF, true);
}
