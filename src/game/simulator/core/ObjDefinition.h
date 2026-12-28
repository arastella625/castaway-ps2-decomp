#ifndef GAME_SIMULATOR_CORE_OBJDEFINITION_H
#define GAME_SIMULATOR_CORE_OBJDEFINITION_H

#include "common/types.h"

// Wii: ObjDefinition, what cXObject's mDef points to. cXObject.h still reads mDef as s16 words;
// only what decompiled code reads through this class is declared. In a header of its own so that
// ObjSelector.h can hold an ObjectDataObjDefinition.
class ObjDefinition {
public:
    u8 pad_0x0[0x14];
    s16 mMasterID;       // 0x14  word 10: shared by the parts of a multi-tile object, 0 for one tile. Name ours
    u8 pad_0x16[0xa6];
    s16 mResourceID;     // 0xbc  ObjectDataObjDefinition takes it as its resource ID
    u8 pad_0xbe[0x2];
    // 0xc0  0 for the whole of a multi-tile object, whose parts have the data (IsPreloaded and
    // ObjectFolder::ForceDataPreload). The class is 0xC4 bytes, from what SaveToIFFFile allocates.
    int field_0xc0;

    void GetMultiTileOffsets(int *x, int *y) const; // 0x253278
};

#endif
