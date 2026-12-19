#ifndef ENGINE_GRAPHICS_EINSTANCE_H
#define ENGINE_GRAPHICS_EINSTANCE_H

#include "common/types.h"

// Wii: EInstance, the base of the things the renderer draws. Only the type enum is declared
// so far; its value names are ours, from the subclass that returns each.
class EInstance {
public:
    u8 pad_0x0[0x80]; // the one inside EHouse is 0x80 bytes

    EInstance();  // 0x17C920  EHouse's constructor calls it
    ~EInstance(); // 0x193000
    enum InstType {
        INST_TYPE_NONE = 0,          // EInstance::GetInstName
        INST_TYPE_FLOOR = 2,         // EIFloor::GetInstName
        INST_TYPE_STATIC_MODEL = 3,  // EIStaticModel::GetInstName
        INST_TYPE_SUB_MODEL = 4,     // EIStaticSubModel::GetInstName
        INST_TYPE_EMITTER = 5        // Emitter::GetInstName
    };

    const char *GetInstName(InstType &type); // 0x191560, in game/level/EInstanceNames.cpp
};

#endif
