#ifndef GAME_UI_TARGETS_TSC6_MMSTARGET_H
#define GAME_UI_TARGETS_TSC6_MMSTARGET_H

#include "common/types.h"
#include "game/ui/targets/tsc5/CHouseSelectMap.h"

// Wii: MMSTarget, a screen that shows the island map. Only the functions decompiled so far are
// declared, as plain member functions; the fields are only the ones they touch.
class MMSTarget {
public:
    u8 pad_0x0[0x88];
    CHouseSelectMap *mMap; // 0x88  Wii +0xA4

    void Update();
    void Draw(ERC *rc);
};

#endif
