#ifndef GAME_UI_TARGETS_TSC5_NV5TARGET_H
#define GAME_UI_TARGETS_TSC5_NV5TARGET_H

#include "common/types.h"
#include "game/ui/targets/tsc5/UIObjectBaseData.h"

// Wii: NV5Target, the build and buy catalog. Only the functions decompiled so far are
// declared, as plain member functions; the fields are only the ones they touch.
class NV5Target : public UIObjectBaseData {
public:
    u32 pad_0x80[0xef];
    int mToolMode; // 0x43c Wii +0x4EA, a byte; InToolMode reads it

    void EnterToolMode(); // 0x2E4D18
    void ExitToolMode();  // 0x2E4D60
};

#endif
