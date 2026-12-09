#ifndef GAME_CAMERADIRECTOR_H
#define GAME_CAMERADIRECTOR_H

#include "common/types.h"

// Wii: CameraDirector, the in-game camera (game/unity on Wii); _globals + 0x1D0 holds the one
// instance. Only what decompiled code calls is declared. cXObjectPrims.cpp has its own view of
// the class, with the state word IsInControl reads.
class CameraDirector {
public:
    u32 pad_0x0[0xac];
    int mState;      // 0x2b0  Wii +0x2AC
    u32 pad_0x2b4[6];
    int mLetterBox;  // 0x2cc  Wii +0x2B9, a byte

    // Wii: IsInControl and GetLetterBox, inlined on PS2 (HUDTarget::ShouldHUDBeVisible). States
    // 0 and 8 aren't in control; the same body as cXObjectPrims.cpp's view.
    bool IsInControl() const
    {
        bool inControl = false;
        if (mState)
            inControl = mState != 8;
        return inControl;
    }
    int GetLetterBox() const { return mLetterBox; }
    // Wii's name; out of line in HUDTarget::ShouldHUDBeVisible. Reads +0x29C.
    bool IsForceDisableHud() const; // 0x346670

    // 0x346220: the same body as the Wii's (Enable, EnableControls, then three EMat4::Id at
    // +0x140, +0x100 and +0x80), and LiveModeChangeHouseStateMachine::Reset calls it through
    // _globals + 0x1D0 where the Wii calls Reset.
    void Reset();
};

#endif
