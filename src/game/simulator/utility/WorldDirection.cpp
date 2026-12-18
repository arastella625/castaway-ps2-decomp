#include "game/simulator/utility/WorldDirection.h"

extern "C" f32 acosf(f32 x); // 0x35D8E0
extern "C" f32 asinf(f32 x); // 0x35D9E0

// Wii: ANGLE_RTOD.
static inline f32 AngleRToD(f32 angle) { return angle * 57.295776f; }

// The angle from +x picks the eighth, and the sign of y the side.
s16 GetObjectDirectionFromWorldDirectionVector(const EVec3 &vector)
{
    f32 x = AngleRToD(acosf(vector.x));
    f32 y = AngleRToD(asinf(vector.y));
    if (x < 22.5f)
        return 6;
    if (x < 67.5f) {
        if (y < -22.5f)
            return 5;
        return 7;
    }
    if (x < 112.5f) {
        if (y < 0.0f)
            return 4;
        return 0;
    }
    if (x < 157.5f) {
        if (y < -22.5f)
            return 3;
        return 1;
    }
    return 2;
}

EVec3 GetWorldDirectionVectorFromObjectDirection(s16 direction)
{
    switch (direction) {
    case 0:
        return EVec3(0.0f, 1.0f, 0.0f);
    case 1:
        return EVec3(-0.7071f, 0.7071f, 0.0f);
    case 2:
        return EVec3(-1.0f, 0.0f, 0.0f);
    case 3:
        return EVec3(-0.7071f, -0.7071f, 0.0f);
    case 4:
        return EVec3(0.0f, -1.0f, 0.0f);
    case 5:
        return EVec3(0.7071f, -0.7071f, 0.0f);
    case 6:
        return EVec3(1.0f, 0.0f, 0.0f);
    case 7:
        return EVec3(0.7071f, 0.7071f, 0.0f);
    }
    return EVec3(0.0f, 0.0f, 0.0f);
}
