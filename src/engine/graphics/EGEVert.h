#ifndef ENGINE_GRAPHICS_EGEVERT_H
#define ENGINE_GRAPHICS_EGEVERT_H

#include "common/types.h"
#include "common/EVec2.h"
#include "common/EVec4.h"

// Wii: EGEVert, one corner of ERC::TriStrip's strip. The two vectors have constructors and the
// rest is copied word by word (Wii __ct and __as). Field names ours, from what
// InteractorVisualizer::DrawFloorRoomPreview puts in them.
struct EGEVert {
    EVec4 mPosition;   // 0x00
    int mNormal[4];    // 0x10  0, 0, 0x7F, 0x80 for straight up
    EVec4 mUV;         // 0x20  only x and y are set
    int mColor[4];     // 0x30
    int field_0x40[4]; // 0x40

    EGEVert() {}
};
STATIC_ASSERT(EGEVert_size, sizeof(EGEVert) == 0x50);

#endif
