#ifndef ENGINE_GRAPHICS_EANIMSETTINGS_H
#define ENGINE_GRAPHICS_EANIMSETTINGS_H

#include "common/types.h"

// What an ERAnim keeps from 0x70, and what an EACTrack starts with: our name. The fields without a
// known use are named by their offsets.
struct EAnimSettings {
    f32 field_0x0;   // 0x00
    f32 field_0x4;   // 0x04
    int field_0x8;   // 0x08
    int field_0xc;   // 0x0C
    u8 field_0x10;   // 0x10
    u8 field_0x11;   // 0x11  0 when the clip loops (ExecutingTrackIsLooping)
    u8 mBlendType;   // 0x12  SetTrackBlend: 0 at once, 1 and 2 smoothly
    u32 field_0x14;  // 0x14  Wii: a float, as the next
    u32 field_0x18;  // 0x18
    f32 field_0x1c;  // 0x1C
    f32 mBlendTime;  // 0x20  what SetTrackBlend passes to SetTrackBlendSmooth
    f32 field_0x24;  // 0x24

    EAnimSettings()
    {
        field_0x0 = 60.0f;
        field_0x8 = 0xFB;
        field_0x10 = 3;
        mBlendType = 1;
        field_0x4 = 1.0f;
        mBlendTime = 0.08f;
        field_0x11 = 0;
        field_0x24 = 0.01f;
        field_0x14 = 0;
        field_0x1c = 0.5f;
        field_0x18 = 0;
        field_0xc = 0xE;
    }
};

#endif
