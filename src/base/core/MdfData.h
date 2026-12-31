#ifndef BASE_CORE_MDFDATA_H
#define BASE_CORE_MDFDATA_H

#include "common/types.h"

// Wii: MdfData, what a model file says about the whole model. The field names are ours.
struct MdfData {
    u32 field_0x0;
    u32 field_0x4;
    u32 field_0x8;
    bool field_0xc; // 0x0C  ERModel::TransformModelUV passes it on
    u32 field_0x10;
    u32 field_0x14;
    u32 field_0x18;
    bool field_0x1c; // 0x1C  the strips get bone weights from where they lie along x
    u32 field_0x20;
    u32 field_0x24;
    u32 field_0x28;
    u32 field_0x2c;
    u32 field_0x30;
    u32 field_0x34;

    MdfData(); // 0x3DFAD8
};

#endif
