#ifndef GAME_SIMULATOR_CORE_ICONGROUP_H
#define GAME_SIMULATOR_CORE_ICONGROUP_H

#include "common/types.h"

// Wii: IconGroup, the icons over a Sim's head. Only what AwarenessManager uses is declared.
class IconGroup {
public:
    enum BalloonType { BALLOON_TYPE_0 }; // value name ours

    static s16 GetBalloonSpriteID(BalloonType type); // 0x1F5270
};

#endif
