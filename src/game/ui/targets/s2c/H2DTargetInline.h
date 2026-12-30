#ifndef GAME_UI_TARGETS_S2C_H2DTARGETINLINE_H
#define GAME_UI_TARGETS_S2C_H2DTARGETINLINE_H

#include "game/simulator/core/Lot.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/ui/targets/s2c/H2DTarget.h"

// H2DTarget::IncPause's body. The s2c targets share one unity file in the original, so RMDTarget's
// constructor and H2DTarget's own functions inline it.
inline void IncPauseInline(bool sounds)
{
    if (H2DTarget::s_PauseCount == 0) {
        if (GetSimulator())
            GetSimulator()->Pause();
        if (sounds) {
            if (GetSoundPlayer())
                GetSoundPlayer()->PauseSounds();
        }
    }
    if (sounds) {
        if (GetSoundPlayer())
            GetSoundPlayer()->SetGameMode(6);
    }
    H2DTarget::s_PauseCount++;
}

#endif
