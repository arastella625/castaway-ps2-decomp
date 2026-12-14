#include "game/misc/PaneItem.h"

void PaneItem::Shutdown()
{
}

void PaneItem::Reset()
{
    mFlags = 1;
}

void PaneItem::CalculateSize()
{
}

void PaneItem::SetPos(EVec2 &pos)
{
    mPos = pos;
}

EVec2 &PaneItem::GetPos()
{
    return mPos;
}

void PaneItem::SetPosX(f32 value)
{
    mPos.x = value;
}

f32 PaneItem::GetPosX() const
{
    return mPos.x;
}

void PaneItem::SetPosY(f32 value)
{
    mPos.y = value;
}

f32 PaneItem::GetPosY() const
{
    return mPos.y;
}

void PaneItem::SetSize(EVec2 &size)
{
    mSize = size;
    ClearDirtySize();
}

// The size is computed on demand: CalculateSize is a virtual that subclasses override.
EVec2 &PaneItem::GetSize()
{
    CalculateSize();
    return mSize;
}

void PaneItem::SetSizeX(f32 value)
{
    mSize.x = value;
    ClearDirtySize();
}

f32 PaneItem::GetSizeX()
{
    CalculateSize();
    return mSize.x;
}

void PaneItem::SetSizeY(f32 value)
{
    mSize.y = value;
    ClearDirtySize();
}

f32 PaneItem::GetSizeY()
{
    CalculateSize();
    return mSize.y;
}
