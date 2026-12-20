#include "game/simulator/core/Lot.h"

// Wii: Room::GetArea (core2).
int Room::GetArea()
{
    return field_0x54 / 2;
}

// Wii: GetAmbientLight.
f32 Room::GetAmbientLight() const
{
    if (field_0x9c || (field_0x98 && !field_0xa4 && field_0xa8 > 0 && mAmbientLight < 0.8f))
        return 0.8f;
    return mAmbientLight;
}
