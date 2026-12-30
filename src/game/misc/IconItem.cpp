#include "game/misc/IconItem.h"
#include "engine/graphics/ERC.h"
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

// The icon is centred on pos; anything but an opaque one is blended.
void DrawIcon(ERC *rc, EVec2 &pos, EVec2 &size, EVec4 &color, ERShader *shader)
{
    EVec2 corner(pos);
    corner.x -= size.x * 0.5f;
    corner.y -= size.y * 0.5f;
    shader->Select(rc, 0);
    if (color.w != 1.0f)
        rc->EnableRasterModes(0x40, 0);
    rc->Rect(corner, EVec2(corner.x + size.x, corner.y + size.y), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), color, 0.0f);
    if (color.w != 1.0f)
        rc->DisableRasterModes(0x40, 0);
}
