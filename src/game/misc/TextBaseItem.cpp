#include "game/misc/TextBaseItem.h"
#include "engine/graphics/ERFont.h"

extern const EVec4 _BLUEBLACK; // 0x515220
extern const EVec4 _YELLOW;    // 0x515250
extern const EVec4 _BLUE;      // 0x515260
extern const EVec4 _LT_GREAY;  // 0x5152C0
extern const EVec4 _DK_GREAY;  // 0x5152D0
extern const EVec4 _ORANGE;    // 0x5152E0

// Wii: s_style, a colour and whether the text has a shadow. Nothing sets the shadows here.
struct TextStyle {
    EVec4 mColor;    // 0x00
    int mDropShadow; // 0x10
} __attribute__((aligned(16)));
enum { kNumStyles = 10 };
extern TextStyle s_style[kNumStyles]; // 0x50FD10
extern bool s_bStyleInited;           // 0x50FE64

void TextBaseItem::Reset()
{
    mFlags = 1;
}

// Wii: CalculateSize hands the text's laid-out size to the virtual SetSize.
void TextBaseItem::CalculateSize()
{
    SetSize(mText.GetActualSize());
}

void TextBaseItem::SetColor(EVec4 &color)
{
    mText.SetColor(color);
}

EVec4 &TextBaseItem::GetColor()
{
    return *mText.mColor;
}

void TextBaseItem::SetAlpha(f32 value)
{
    mText.mColor->w = value;
}

f32 TextBaseItem::GetAlpha()
{
    return mText.mColor->w;
}

void TextBaseItem::SetShadowAlpha(f32 value)
{
    mText.mShadowAlpha = value;
}

f32 TextBaseItem::GetShadowAlpha()
{
    return mText.mShadowAlpha;
}

void TextBaseItem::SetShadowSize(f32 value)
{
    mText.mShadowSize = value;
}

f32 TextBaseItem::GetShadowSize()
{
    return mText.mShadowSize;
}

void TextBaseItem::SetPos(EVec2 &pos)
{
    mText.mPos = pos;
}

EVec2 &TextBaseItem::GetPos()
{
    return mText.mPos;
}

void TextBaseItem::SetPosX(f32 value)
{
    mText.mPos.x = value;
}

f32 TextBaseItem::GetPosX()
{
    return mText.mPos.x;
}

void TextBaseItem::SetPosY(f32 value)
{
    mText.mPos.y = value;
}

f32 TextBaseItem::GetPosY()
{
    return mText.mPos.y;
}

// The selected item is drawn larger and in style 9, then put back.
void TextBaseItem::Draw(ERC *rc, f32 alpha)
{
    if (!IsEnabled())
        return;
    ItemStyle style = mStyle;
    f32 size = mText.GetFontSize();
    if (IsSelected()) {
        SetFontSize(size * 1.178f);
        if (style != 7)
            SetStyle((ItemStyle)9);
    }
    mText.DrawText(rc, alpha);
    if (IsSelected()) {
        SetFontSize(size);
        SetStyle(style);
    }
}

void TextBaseItem::SetStyle(ItemStyle style)
{
    mStyle = style;
    if (!s_bStyleInited) {
        s_style[0].mColor = _WHITE;
        s_style[1].mColor = _BLUEBLACK;
        s_style[2].mColor = _BLUE;
        s_style[3].mColor = _DK_GREAY;
        s_style[4].mColor = _LT_GREAY;
        s_style[5].mColor = _WHITE;
        s_style[6].mColor = _YELLOW;
        s_style[7].mColor = _BLUE;
        s_style[8].mColor = _WHITE;
        s_style[9].mColor = _ORANGE;
        s_bStyleInited = true;
    }
    mText.SetColor(s_style[style].mColor);
    mText.SetDropShadow(s_style[style].mDropShadow);
}
