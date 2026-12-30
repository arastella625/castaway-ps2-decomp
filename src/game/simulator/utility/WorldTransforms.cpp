#include "common/EVec3.h"
#include "common/EVec4.h"
#include "game/simulator/core/cXObject.h"

extern "C" f32 ceilf(f32 x);
extern "C" f32 floorf(f32 x);
extern "C" f32 cosf(f32 x);
extern "C" f32 sinf(f32 x);

// Wii: RotationAxis, an enum. Names of the values ours.
enum RotationAxis { kRotationX, kRotationY, kRotationZ };

// Wii's name. A turn about one axis, row by row.
EMat4 RotationTf(RotationAxis axis, const f32 &angle)
{
    f32 c = cosf(angle);
    f32 s = sinf(angle);
    EMat4 result;
    EVec4 *rows = (EVec4 *)&result;
    switch (axis) {
    case kRotationX:
        rows[0] = EVec4(1.0f, 0, 0, 0);
        rows[1] = EVec4(0, c, s, 0);
        rows[2] = EVec4(0, -s, c, 0);
        rows[3] = EVec4(0, 0, 0, 1.0f);
        break;
    case kRotationY:
        rows[0] = EVec4(c, 0, -s, 0);
        rows[1] = EVec4(0, 1.0f, 0, 0);
        rows[2] = EVec4(s, 0, c, 0);
        rows[3] = EVec4(0, 0, 0, 1.0f);
        break;
    case kRotationZ:
        rows[0] = EVec4(c, s, 0, 0);
        rows[1] = EVec4(-s, c, 0, 0);
        rows[2] = EVec4(0, 0, 1.0f, 0);
        rows[3] = EVec4(0, 0, 0, 1.0f);
        break;
    default:
        result.Id();
        break;
    }
    return result;
}

// Wii's name. A tile is three units wide, and has sixteen parts.
FTilePt WorldToIso(const EVec3 &world)
{
    FTilePt tile;
    // Half away from zero.
    f32 x = world.z * (16.0f / 3.0f);
    if (x < 0.0f)
        x = ceilf(x - 0.5f);
    else
        x = floorf(x + 0.5f);
    f32 y = world.x * (16.0f / 3.0f);
    if (y < 0.0f)
        y = ceilf(y - 0.5f);
    else
        y = floorf(y + 0.5f);
    tile.mX = (int)x;
    tile.mY = (int)y;
    return tile;
}

// Wii's name. The turn of an object's direction, in eighths of a circle.
EMat4 ObjectRotationTf(int direction)
{
    f32 angle = direction * 0.125f * 2.0f * 3.14159265f;
    return RotationTf(kRotationY, angle);
}
