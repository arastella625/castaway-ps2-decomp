#ifndef ENGINE_GRAPHICS_ELIGHTS_H
#define ENGINE_GRAPHICS_ELIGHTS_H

#include "common/EVec3.h"
#include "common/types.h"

// Wii: ELights, the lights a Draw hands the render context. The layout is from
// SimImageMaker::SetToDefaultValues, which sets an ambient colour and three directional lights.
class ELights {
public:
    struct Directional {
        EVec3 mColor;        // 0x00
        EVec3 mDirection;    // 0x0c
    };
    struct Point {
        EVec3 mPosition;     // 0x00  the four fields are ELightGrid::LightData's
        f32 mFalloff;        // 0x0c
        EVec3 mColor;        // 0x10
        class EILight *mLight; // 0x1c

        Point() : mFalloff(0.0f), mLight(0) {}
    };

    EVec3 mAmbient;          // 0x00
    u32 pad_0xc;             // 0x0c
    Directional mDirectional[4]; // 0x10
    Point mPoints[4];        // 0x70
    int mNumDirectional;     // 0xf0
    int mNumPoints;          // 0xf4

    ELights() : mNumDirectional(0), mNumPoints(0) {}
};
STATIC_ASSERT(ELights_size, sizeof(ELights) == 0xf8);

#endif
