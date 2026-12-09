#ifndef GAME_UI_TARGETS_TSC5_MSSTARGET_H
#define GAME_UI_TARGETS_TSC5_MSSTARGET_H

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: MSSTarget, the music-selection screen that the options screen (O2TTarget) opens and
// keeps at +0x280. Only what O2TTarget calls is declared; the layout is not proved yet.
// CommitMusicSelections (0x2E3C60) copies six words from +0x128 into OptionsRecon +0x60
// (Wii: +0x150 into +0x2C) and returns 0 when there are no options.
class MSSTarget : public UIObjectBase {
public:
    int CommitMusicSelections(); // 0x2E3C60
};

#endif
