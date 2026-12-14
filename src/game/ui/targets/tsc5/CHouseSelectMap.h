#ifndef GAME_UI_TARGETS_TSC5_CHOUSESELECTMAP_H
#define GAME_UI_TARGETS_TSC5_CHOUSESELECTMAP_H

#include "common/types.h"

class ERC;

// Wii: CHouseSelectMap, the island map the house selection screens draw. Only what callers use.
class CHouseSelectMap {
public:
    ~CHouseSelectMap(); // 0x2C4618
    void Update();      // 0x2C4CA0
    void Draw(ERC *rc); // 0x2C57E8
};

#endif
