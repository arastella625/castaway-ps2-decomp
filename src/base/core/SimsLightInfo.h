#ifndef BASE_CORE_SIMSLIGHTINFO_H
#define BASE_CORE_SIMSLIGHTINFO_H

#include "common/EVec3.h"

class EFile;

// Wii: SimsLightInfo, a light in a model file. What the fields mean is open; the sizes are the
// ones Read passes.
struct SimsLightInfo {
    u16 field_0x0;
    u16 field_0x2;
    u32 field_0x4;
    EVec3 field_0x8;
    u32 field_0x14;
    u32 field_0x18;

    void Read(EFile *file); // 0x3DF9F8
};

#endif
