#ifndef GAME_LEVEL_INSTANCEDATA_H
#define GAME_LEVEL_INSTANCEDATA_H

#include "common/EBoundSphere.h"
#include "common/EVec3.h"
#include "common/types.h"
#include "engine/graphics/ELights.h"
#include "engine/resource/ERModel.h"
#include "game/level/DigestGeomShaderPtr.h"

// Wii: InstanceData, what every drawn instance keeps about its model: EIStaticModel at 0x150,
// EIStaticSubModel at 0x84 and EMidLotInstance at 0x1c. GetInstanceData returns it, and one
// instance can draw another's model through it (EMidLotInstance::Draw).
class InstanceData {
public:
    EBoundSphere mBoundSphere;     // 0x00  GetBoundSphere
    EVec3 field_0x10;              // 0x10
    u32 mModelID;                  // 0x1c  EIStaticModel::SetModel. Name ours
    u32 mModifiableColor;          // 0x20  ModifyColor, GetModifiableColor
    DigestGeomShaderPtr *mDigests; // 0x24  one for each shader, in sub-model order
    int mNumDigests;               // 0x28
    ERModel *mModel;               // 0x2c
    int field_0x30;                // 0x30  a byte on Wii: EIStaticModel::SetModel's bool
    ELights mLights;               // 0x34
    ELights field_0x12c;           // 0x12c

    // Leaves the sphere unset; the owners clear it, and all of this again.
    InstanceData() : mModelID(0), mModifiableColor(0), mDigests(0), mNumDigests(0), mModel(0), field_0x30(0) {}
};
STATIC_ASSERT(InstanceData_size, sizeof(InstanceData) == 0x224);

#endif
