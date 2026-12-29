#include "game/ERoomWall.h"
#include "engine/graphics/E3DWindow.h"

int EIFenceWall::VisibilityTest(E3DWindow &window)
{
    return window.Test(*GetBounds());
}

f32 EIFenceWall::GetFenceMeterValue()
{
    return m_fenceCount * 0.005f;
}
