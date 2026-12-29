#ifndef ENGINE_GRAPHICS_EGEVERT_H
#define ENGINE_GRAPHICS_EGEVERT_H

#include "common/EVec2.h"
#include "common/EVec4.h"

// Wii: EGEVert, a whole vertex as ERC's strips and lists take them. ERC::DrawBox fills some and
// copies them member by member, which gives the types. Names ours.
struct EGEVert {
    EVec4 mPosition; // 0x00  w is 1
    int mNormal[4];  // 0x10  DrawBox: (0, 0, 127, 0)
    EVec4 mUVs;      // 0x20  two pairs, one for each texture; DrawBox sets the first
    int mColor[4];   // 0x30  128 is full
    int field_0x40[4];

    void SetUV(const EVec2 &uv)
    {
        mUVs.x = uv.x;
        mUVs.y = uv.y;
    }
};
STATIC_ASSERT(EGEVert_size, sizeof(EGEVert) == 0x50);

#endif
