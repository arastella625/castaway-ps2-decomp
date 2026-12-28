#include "game/misc/TextBaseItem.h"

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
