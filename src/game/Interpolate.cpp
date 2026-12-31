#include "game/Interpolate.h"
#include "common/EVec3Length.h"

template <> bool InterpolateSmooth(EVec3 *value, const EVec3 &to, f32 speed, f32 seconds)
{
    EVec3 distance = to - *value;
    f32 length = Mag(distance);
    if (length > 0.01f) {
        f32 step = length * speed * seconds;
        if (step > length)
            step = length;
        *value += step * distance / length;
        return false;
    }
    *value = to;
    return true;
}
