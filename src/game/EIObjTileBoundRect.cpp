#include "game/EIObjTileBoundRect.h"

void EIObjTileBoundRect::AddTilePt(const CTilePt &tile)
{
    if (!PtInRect(tile)) {
        EIObjTileBoundRect rect(tile);
        x = x < rect.x ? x : rect.x;
        z = z < rect.z ? z : rect.z;
        y = y > rect.y ? y : rect.y;
        w = w > rect.w ? w : rect.w;
    }
}

void EIObjTileBoundRect::Set(const CTilePt &tile)
{
    f32 tileX = tile.GetXOutOfLine();
    f32 tileY = tile.GetYOutOfLine();
    x = tileX - 0.5f;
    y = tileX + 0.5f;
    z = tileY - 0.5f;
    w = tileY + 0.5f;
}

int EIObjTileBoundRect::PtInRect(const CTilePt &tile) const
{
    f32 tileX = tile.GetXOutOfLine();
    f32 tileY = tile.GetYOutOfLine();
    return PtInRect(tileX, tileY);
}

void EIObjTileBoundRect::GetCenter(EVec2 &center) const
{
    center.x = x + (y - x) * 0.5f;
    center.y = z + (w - z) * 0.5f;
}
