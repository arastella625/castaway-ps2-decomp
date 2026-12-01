#include "game/misc/IconItem.h"
#include "engine/graphics/ERShader.h"

void IconItem::Startup()
{
    mShader = 0;
}

void IconItem::Shutdown()
{
    ReleaseShader();
}

void IconItem::Draw(ERC *rc, f32 alpha)
{
    if ((mFlags & 1) && mShader && rc) {
        CalculateSize();
        EVec4 color(mColor);
        color.w = mAlpha * alpha;
        if (color.w != 0.0f) {
            DrawIcon(rc, mPos, mSize, color, mShader);
        }
    }
}

void IconItem::SetColor(EVec4 &color)
{
    mColor = color;
    mAlpha = color.w;
}

EVec4 IconItem::GetColor()
{
    EVec4 color(mColor);
    color.w = mAlpha;
    return color;
}

void IconItem::ReleaseShader()
{
    RESOURCE_DELREF(mShader);
}
