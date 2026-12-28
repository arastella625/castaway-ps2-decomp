#include "game/ERoomWall.h"
#include "engine/graphics/E3DWindow.h"

int EIFenceWall::VisibilityTest(E3DWindow &window)
{
    return window.Test(*GetBounds());
}
