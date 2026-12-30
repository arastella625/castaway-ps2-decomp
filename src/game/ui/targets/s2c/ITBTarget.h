#ifndef GAME_UI_TARGETS_S2C_ITBTARGET_H
#define GAME_UI_TARGETS_S2C_ITBTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

class BString2;
class UIDialog;

// Wii: ITBTarget, the intro thought balloon. PS2 vtable 0x4CE2F0: the destructor (0x2A43F8)
// stores it at +0x84; Draw is UIObjectBase's. The fields from +0x88 are Wii's from +0xA4 with
// the byte flags as 4-byte bools. Names ours.
class ITBTarget : public UIObjectBase {
public:
    bool mLoaded;      // 0x88  set when Flash asks "ITB_exists"
    bool mShown;       // 0x8c  Wii 0xA5, cleared by "ITB_hide_callback"
    BString2 *mText;   // 0x90  Wii 0xA8, the balloon's text
    int mState;        // 0x94  Wii 0xAC: 2 bubble, 3 big bubble, 4 text shown
    bool mTyping;      // 0x98  Wii 0xB0, cleared when the text finishes or the balloon hides

    bool mHideRequested; // 0x9c  Wii calls HideIntroThoughtBalloon where this is cleared
    f32 mReadTime;     // 0xa0  Wii 0xB4, in 30ths of a second; UpdateIntroThoughtBalloon counts down

    ITBTarget();       // 0x2A3DC0
    virtual ~ITBTarget();                                          // 0x2A43F8
    virtual void SetVariable(const char *name, const char *value); // 0x2BCB60
    virtual int GetVariable(const char *name);                     // 0x2BCC68, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2BCCE8, a u16 *
    virtual void Update();                                         // 0x2A4558

    void SpawnIntroThoughtBalloon(UIDialog *dialog); // 0x2A4910
    void UpdateIntroThoughtBalloon();                // 0x2BCDA8
    f32 GetUserReadTime();                           // 0x2BCE10
};

#endif
