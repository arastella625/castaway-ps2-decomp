#ifndef GAME_PLAYERCHEATS_H
#define GAME_PLAYERCHEATS_H

#include "common/types.h"
#include "engine/core/EClockMan.h"

class EController;

// Wii: PlayerCheats, which watches the controller for the button sequences of the player's
// cheats. It keeps the last six buttons in a ring. Field names ours.
class PlayerCheats {
public:
    enum { kNumButtons = 6 };

    EClock mClock;            // 0x00
    f32 mLastTime;            // 0x08  milliseconds, of the last button
    int mIndex;               // 0x0c  where the next button goes, and so the oldest one
    int mPurge;               // 0x10  Wii +0x18, a byte: forget the buttons first
    u16 mButtons[kNumButtons]; // 0x14

    // Wii's names; StartClock is inlined on PS2 (ESimsApp::Init).
    void StartClock() { _pClockMan->Start(&mClock); }
    int GetNextIndex(int &index) const;     // 0x343F40
    bool IsSingleButton(u16 buttons) const; // 0x343F60
    void PurgeBtnMemory();                  // 0x343FA8
    u16 CreateBtnMask() const;              // 0x343FD8
    bool Capture(EController *controller);  // 0x2FEBB8, whether a cheat was toggled
};

extern PlayerCheats g_playerCheats; // 0x5118B8

#endif
