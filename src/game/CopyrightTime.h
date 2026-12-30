#ifndef GAME_COPYRIGHTTIME_H
#define GAME_COPYRIGHTTIME_H

#include "game/GameData.h"

// Include engine/core/EClockMan.h or game/simulator/core/SoundPlayer.h first: each has its own view
// of the clock, and a file can't have both. That is why these two are not in GameData.h.
inline bool GameData::CopyrightUpLongEnough() const
{
    return _pClockMan->GetSec(&_sysclock) - mCopyrightTimer.mStart > 5.0f;
}

inline void GameData::CopyrightUpdate()
{
    if (CopyrightIsFadedIn() && !CopyrightIsFadedOut() && !CopyrightIsFadeOut() && CopyrightUpLongEnough())
        CopyrightFadeOut();
}

#endif
