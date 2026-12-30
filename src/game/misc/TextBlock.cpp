#include "game/misc/TextBlock.h"
#include "engine/graphics/ERFont.h"
#include "game/simulator/utility/BString2.h"

void TextBlock::SetDirty()
{
    mFlags |= 0x10000000;
}

// The colour is only allocated once: Clear also runs on a block in use.
void TextBlock::Clear()
{
    field_0x0 = 0;
    mPos = EVec2(0.0f);
    field_0xc = EVec2(0.0f);
    field_0x14 = EVec2(0.0f);
    mActualSize = EVec2(0.0f);
    if (!mColor)
        mColor = new EVec4;
    *mColor = EVec4(1.0f);
    mShadowAlpha = 1.0f;
    mShadowSize = 2.0f;
    mFont = 0;
    mFontSize = 0.0f;
    mFlags = 0;
    field_0x3c = 0;
    field_0x40 = 0;
    field_0x44 = 0;
    mLineGap = 0.0f;
}

// Wii: IsSpaceW.
static inline bool IsSpaceW(u16 c) { return c == 0x20 || (c >= 9 && c <= 0xD); }

// Breaks the text at new lines, and at the last space before a line gets too wide. Without an
// RC it only measures. Flag 0x80000000 says lines are left out above, 0x40000000 below y.
void TextBlock::DrawWrappedText(ERC *rc, EVec2 &pos, f32 y, f32 alpha)
{
    if (!field_0x0)
        return;
    if (mFlags & 0x10000000) {
        mFlags &= ~0x10000000;
        DrawWrappedText(0, pos, y, 1.0f);
    }
    mFont->SetSize(mFontSize, 1.0f, true);
    EVec4 color(*mColor);
    color.w *= alpha;
    if (color.w == 0.0f)
        return;
    mFont->SetColor(color);
    int wraps = 0;
    int number = 0;
    mFont->Select(rc);
    EVec2 size = mFont->GetStringSize(BString2::s_empty.c_str(), 0, true);
    f32 height = size.y;
    height += mLineGap;
    u16 *text = (u16 *)field_0x0;
    u16 line[0x100];
    EVec2 at(pos);
    f32 width = field_0xc.x;
    if (width != 0.0f)
        width -= 2.0f * field_0x14.x;
    if ((mFlags & 8) && rc)
        at.y -= field_0x40 * height * 0.5f;
    mFlags &= 0x3FFFFFFF;
    if (!rc) {
        mActualSize = EVec2(0.0f);
        field_0x40 = 0;
    }
    while (*text) {
        memset(line, 0, sizeof(line));
        int length = 0;
        u16 *out = line;
        bool done = false;
        int space = 0;
        while (*text && !done) {
            *out = *text;
            if (*text == '\n') {
                text++;
                done = true;
                continue;
            }
            size = mFont->GetStringSize(out, 0, true);
            if (IsSpaceW(*text))
                space = length;
            if (width > 0.0f) {
                if (mFont->GetStringSize(line, 0, true).x > width) {
                    int back = length - space;
                    done = true;
                    wraps++;
                    if (back) {
                        if (length == back) {
                            back = 0;
                            text--;
                        }
                        length -= back;
                        line[length--] = 0;
                        text -= back;
                    } else {
                        line[length--] = 0;
                    }
                }
            }
            length++;
            out++;
            text++;
            if (length >= 0xFE)
                break;
        }
        if (done || line[0]) {
            line[length] = 0;
            EVec2 lineSize = mFont->GetStringSize(line, 0, true);
            if (!rc && lineSize.x > mActualSize.x)
                mActualSize.x = lineSize.x;
            if (number >= field_0x3c) {
                if (rc) {
                    EFontAlignX alignX = (EFontAlignX)((mFlags & 1) ? 0 : 2);
                    EFontAlignY alignY = (EFontAlignY)((mFlags & 4) ? 2 : 0);
                    if (mFlags & 0x80)
                        mFont->DrawDs(rc, line, at, alignX, alignY, 0, mShadowSize, mShadowAlpha * alpha, true);
                    else
                        mFont->Draw(rc, line, at, alignX, alignY, 0, 0, (EFontMatrixType)0, 0, true);
                }
                at.x = pos.x;
                at.y += height;
                if (!rc)
                    field_0x40++;
                if (at.y > y)
                    mFlags |= 0x40000000;
            } else {
                number++;
                mFlags |= 0x80000000;
            }
            if (!rc)
                mActualSize.y += height;
        }
    }
    if (!rc)
        field_0x44 = wraps;
}

// Laying the text out without an RC works the sizes out.
void TextBlock::CalcSizes()
{
    DrawText(0, 1.0f);
}
