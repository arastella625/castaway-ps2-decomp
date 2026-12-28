#include "common/EVec2.h"

extern "C" f32 floorf(f32 value);

// Keeps each coordinate `radius` away from the tile's edges and from its middle, where the
// diagonal wall is.
void CollisionMap::HandleDiagonalCollision(EVec2 &location, f32 radius)
{
    f32 floor = floorf(location.x);
    if (location.x - radius < floor)
        location.x = floor + radius;
    else if (location.x + radius > floor + 1.0f)
        location.x = floor + 1.0f - radius;
    else if (location.x > floor + 0.5f && location.x - radius < floor + 0.5f)
        location.x = floor + 0.5f + radius;
    else if (location.x < floor + 0.5f && location.x + radius > floor + 0.5f)
        location.x = floor + 0.5f - radius;

    floor = floorf(location.y);
    if (location.y - radius < floor)
        location.y = floor + radius;
    else if (location.y + radius > floor + 1.0f)
        location.y = floor + 1.0f - radius;
    else if (location.y > floor + 0.5f && location.y - radius < floor + 0.5f)
        location.y = floor + 0.5f + radius;
    else if (location.y < floor + 0.5f && location.y + radius > floor + 0.5f)
        location.y = floor + 0.5f - radius;
}
