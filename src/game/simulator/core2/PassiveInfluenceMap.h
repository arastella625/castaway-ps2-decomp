#ifndef GAME_SIMULATOR_CORE2_PASSIVEINFLUENCEMAP_H
#define GAME_SIMULATOR_CORE2_PASSIVEINFLUENCEMAP_H

#include "common/types.h"

class PassiveInfluenceItem;

// Wii: PassiveInfluenceMap, which influences reach each tile. Its fields aren't laid out.
class PassiveInfluenceMap {
public:
    void CalculateTargetArea(PassiveInfluenceItem *item); // 0x1DB3D8
};

#endif
