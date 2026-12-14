#ifndef GAME_SIMULATOR_OBJECTDATA_OBJECTDATAIDINLINE_H
#define GAME_SIMULATOR_OBJECTDATA_OBJECTDATAIDINLINE_H

#include "game/simulator/core/Behavior.h"

// ObjectDataID's constructors as inlines, for objectdata's own files. PS2's objectdata unit
// inlines them (TreeTableQuickData::GetDataID and Load) while core2's calls the out-of-line
// copies in ObjectDataID.cpp (0x25C5B8, 0x25C5C8), so the original defined them where only
// this unit saw the bodies. Never include this in ObjectDataID.cpp, which defines them out of
// line.

inline ObjectDataID::ObjectDataID(u32 resFile, u16 id)
{
    field_0x0 = resFile;
    field_0x4 = id;
}

inline ObjectDataID::ObjectDataID(const ObjectDataID &other)
{
    field_0x0 = other.field_0x0;
    field_0x4 = other.field_0x4;
}

#endif
