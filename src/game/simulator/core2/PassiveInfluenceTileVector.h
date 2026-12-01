#ifndef GAME_SIMULATOR_CORE2_PASSIVEINFLUENCETILEVECTOR_H
#define GAME_SIMULATOR_CORE2_PASSIVEINFLUENCETILEVECTOR_H

#include "common/types.h"

// Ours: the tiles a passive influence covers, a 16-byte vector on both builds (the Wii's
// m_TileVector symbols are 16 bytes). The element type is not known yet, so it stays opaque.
struct PassiveInfluenceTileVector {
    u32 words[4];
};

#endif
