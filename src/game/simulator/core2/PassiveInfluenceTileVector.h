#ifndef GAME_SIMULATOR_CORE2_PASSIVEINFLUENCETILEVECTOR_H
#define GAME_SIMULATOR_CORE2_PASSIVEINFLUENCETILEVECTOR_H

#include "common/types.h"
#include "common/eastl.h"

// Wii: TilePt, one tile a passive influence covers, 8 bytes (the destructors step through the
// vectors by 8). What the two words hold is not known yet.
struct TilePt {
    int field_0x0; // 0x00
    int field_0x4; // 0x04
};

// Ours: the Wii's eastl::vector<TilePt>, the tiles a passive influence covers (m_TileVector).
typedef eastl::vector<TilePt, eastl::allocator> PassiveInfluenceTileVector;

#endif
