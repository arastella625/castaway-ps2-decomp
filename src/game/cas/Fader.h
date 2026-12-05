#ifndef GAME_CAS_FADER_H
#define GAME_CAS_FADER_H

#include "common/types.h"

// Wii: Fader (game/cas), a fade's three values and its state, from the Wii constructor.
// Only the inlined calls the states use are written.
class Fader {
public:
    f32 field_0x0;   // 0x00
    f32 field_0x4;   // 0x04
    f32 field_0x8;   // 0x08
    u32 mState;      // 0x0c  0 after the constructor; FadeActivate sets 0x10

    void FadeActivate() { mState = 0x10; }
    // The state is read after the float stores, so it is written last.
    void FadeIn(f32 seconds)
    {
        field_0x8 = seconds;
        field_0x0 = seconds;
        field_0x4 = 1.0f / seconds;
        mState = (mState & ~0xe) | 1;
    }
};

#endif
