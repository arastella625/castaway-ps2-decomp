#include "engine/core/EClockMan.h"
#include "game/GameData.h"

// Wii: fades the copyright line in over half a second and out over one, with no step longer than
// a thirtieth. True on the frame a fade ends. Wii keeps the time in a QTimer and resets it here.
bool GameData::CopyrightUpdate(f32 seconds)
{
    bool done = false;
    if (mCopyrightFlags & 3) {
        f32 alpha = mCopyrightAlpha;
        if (seconds > 1.0f / 30.0f)
            seconds = 1.0f / 30.0f;
        if (mCopyrightFlags & 1) {
            seconds *= 2.0f;
            alpha += seconds;
            if (alpha >= 1.0f) {
                done = true;
                mCopyrightFlags = (mCopyrightFlags & ~1u) | 4;
                f32 *timer = &mCopyrightTimer.mStart;
                timer[0] = timer[1] = _pClockMan->GetSec(&_sysclock);
                alpha = 1.0f;
            }
        } else if (mCopyrightFlags & 2) {
            alpha -= seconds;
            if (alpha < 0.0f) {
                alpha = 0.0f;
                done = true;
                mCopyrightFlags = (mCopyrightFlags & ~2u) | 8;
            }
        }
        mCopyrightAlpha = alpha;
    }
    return done;
}
