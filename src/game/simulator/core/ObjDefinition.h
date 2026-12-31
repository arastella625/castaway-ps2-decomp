#ifndef GAME_SIMULATOR_CORE_OBJDEFINITION_H
#define GAME_SIMULATOR_CORE_OBJDEFINITION_H

#include "common/types.h"

// Wii: ObjDefinition, what cXObject's mDef points to. cXObject.h still reads mDef as s16 words;
// only what decompiled code reads through this class is declared. In a header of its own so that
// ObjSelector.h can hold an ObjectDataObjDefinition.
class ObjDefinition {
public:
    u8 pad_0x0[0x12];
    s16 mType;           // 0x12  the kind of object: 2 is a Sim (ObjSelector::GetIsPerson). Name ours
    s16 mMasterID;       // 0x14  word 10: shared by the parts of a multi-tile object, 0 for one tile. Name ours
    s16 mSubIndex;       // 0x16  word 11: the part's x and y in it, a byte each; -1 for the master. Name ours
    u8 pad_0x18[0x4];
    int mGUID;           // 0x1c  name ours
    s16 field_0x20;      // 0x20  ObjectFolder::AddSelector can leave out the types that have it
    u8 pad_0x22[0x2];
    s16 mPrice;          // 0x24  word 18: a new object's value, variable 0x29. Name ours
    u8 pad_0x26[0x8e];
    s16 mNumTypeAttributes; // 0xb4  the size of the type's ObjectTypeAttrBlock. Name ours
    u8 pad_0xb6[0x6];
    s16 mResourceID;     // 0xbc  ObjectDataObjDefinition takes it as its resource ID
    u8 pad_0xbe[0x2];
    // 0xc0  0 for the whole of a multi-tile object, whose parts have the data (IsPreloaded and
    // ObjectFolder::ForceDataPreload). The class is 0xC4 bytes, from what SaveToIFFFile allocates.
    int field_0xc0;

    void GetMultiTileOffsets(int *x, int *y) const; // 0x253278
};

#endif
