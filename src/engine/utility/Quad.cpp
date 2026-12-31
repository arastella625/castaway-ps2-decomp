#include "engine/utility/Quad.h"
#include "common/EVec3Length.h"
#include "common/EVecMath.h"

// NormalizeXY with the 0 read before the square root; both functions below need that order.
static inline void NormalizeOnGround(EVec3 &v)
{
    f32 zero = 0.0f;
    f32 length = MagXY(v);
    if (length != zero) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
    }
}

bool Quad::IsInQuad(const EVec3 *point) const
{
    const EVec3 *corner = mCorners;
    const EVec3 *next = corner;
    for (int i = 0; i < 4; i++, corner++) {
        if (((i + 1) & 3) == 0)
            next = mCorners;
        else
            next++;
        EVec3 edge = *next - *corner;
        EVec3 normal(edge.y, -edge.x, 0.0f);
        NormalizeOnGround(normal);
        if (Dot(normal, *point - *corner) >= 0.0f)
            return false;
    }
    return true;
}

bool Quad::PinToQuad(EVec3 *point) const
{
    bool moved = false;
    const EVec3 *corner = mCorners;
    const EVec3 *next = corner;
    for (int i = 0; i < 4; i++, corner++) {
        if (((i + 1) & 3) == 0)
            next = mCorners;
        else
            next++;
        EVec3 edge = *next - *corner;
        EVec3 normal(edge.y, -edge.x, 0.0f);
        NormalizeOnGround(normal);
        EVec3 toPoint = *point - *corner;
        f32 distance = Dot(normal, toPoint);
        if (distance >= 0.0f) {
            *point += normal * -distance;
            moved = true;
        }
    }
    return moved;
}
