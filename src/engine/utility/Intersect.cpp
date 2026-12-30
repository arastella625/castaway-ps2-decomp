#include "engine/utility/Intersect.h"

extern "C" f32 sinf(f32 x); // 0x35D7F0
extern "C" f32 cosf(f32 x); // 0x35D600

// Whether `point` is on the right of the line. Name ours.
static inline bool IsRightOf(EVec2 point, EVec2 from, EVec2 to)
{
    bool result = false;
    if ((point.y - from.y) * (to.x - from.x) - (point.x - from.x) * (to.y - from.y) < 0.0f)
        result = true;
    return result;
}

bool IsRectTouchingArc(EVec2 center, EVec2 direction, f32 radius, EVec2 min, EVec2 max)
{
    if (min.x <= center.x && min.y <= center.y && center.x <= max.x && center.y <= max.y)
        return true;
    bool insideRight = false;
    bool insideLeft = false;
    EVec2 corners[4];
    corners[0] = min;
    corners[1] = max;
    corners[2].x = min.x;
    corners[2].y = max.y;
    corners[3].x = max.x;
    corners[3].y = min.y;
    EVec2 left(center);
    f32 c = cosf(radius);
    f32 s = sinf(radius);
    left.x += c * direction.x - s * direction.y;
    left.y += c * direction.y + s * direction.x;
    s = -s;
    EVec2 right;
    right.x = center.x + (c * direction.x - s * direction.y);
    right.y = center.y + (c * direction.y + s * direction.x);
    for (int i = 0; i < 4; i++) {
        EVec2 offset = corners[i] - center;
        if (direction.x * offset.x + direction.y * offset.y > 0.0f) {
            if (!insideLeft && IsRightOf(corners[i], center, left))
                insideLeft = true;
            if (!insideRight && IsRightOf(corners[i], right, center))
                insideRight = true;
        }
    }
    return insideRight && insideLeft;
}
