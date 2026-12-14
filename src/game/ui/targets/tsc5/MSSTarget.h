#ifndef GAME_UI_TARGETS_TSC5_MSSTARGET_H
#define GAME_UI_TARGETS_TSC5_MSSTARGET_H

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: MSSTarget, the music-selection screen that the options screen (O2TTarget) opens and
// keeps at +0x280. Only what O2TTarget calls is declared.
class MSSTarget : public UIObjectBase {
public:
    u8 pad_0x88[0xa0];
    u32 mSelections[6]; // 0x128  Wii +0x150

    // Copies the selections to the options; 0 when there are no options.
    int CommitMusicSelections(); // 0x2E3C60
};

#endif
