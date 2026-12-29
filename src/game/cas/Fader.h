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
    // 0x0c  0 after the constructor. Bit 0 fading in, 1 fading out, 2 faded in, 3 faded out,
    // 4 active.
    u32 mState;

    Fader()
    {
        field_0x0 = 0.0f;
        field_0x4 = 0.0f;
        field_0x8 = 0.0f;
        mState = 0;
    }

    void FadeActivate() { mState = 0x10; }
    void FadeDeactivate() { mState = 0; }
    bool IsActive() { return (mState & 0x10) != 0; }
    // The state is read after the float stores, so it is written last.
    void FadeIn(f32 seconds)
    {
        field_0x8 = seconds;
        field_0x0 = seconds;
        field_0x4 = 1.0f / seconds;
        mState = (mState & ~0xe) | 1;
    }
    // Wii: field_0x8 is the time left, field_0x4 one over the fade's length.
    void FadeOut(f32 seconds)
    {
        field_0x8 = seconds;
        field_0x0 = seconds;
        field_0x4 = 1.0f / seconds;
        mState = (mState & ~0xd) | 2;  // Wii: -14, so bit 1 stays and bit 0 goes
    }
    void FadeUpdate(f32 seconds)
    {
        if (!(mState & 0x10) || field_0x8 == 0.0f) {
            mState &= ~0xe;
            return;
        }
        field_0x8 -= seconds;
        if (field_0x8 <= 0.0f) {
            field_0x8 = 0.0f;
            if (mState & 1)
                mState = (mState & ~1) | 4;
            else if (mState & 2)
                mState = (mState & ~2) | 8;
        }
    }
    // GCC folds the tests of bits 1 and 3 into an arithmetic shift and a mask
    // (TheSimsMaxisLogoState::Update).
    bool IsFadingIn() { return (mState & 1) != 0; }
    bool IsFadingOut() { return (mState & 2) != 0; }
    bool IsFadedIn() { return (mState & 4) != 0; }
    bool IsFadedOut() { return (mState & 8) != 0; }
    f32 GetFadeOpacity()
    {
        if (mState & 1)
            return (field_0x0 - field_0x8) * field_0x4;
        if (mState & 2)
            return field_0x8 * field_0x4;
        if (mState & 4)
            return 1.0f;
        if (mState & 8)
            return 0.0f;
        return 0.0f;
    }
};

#endif
