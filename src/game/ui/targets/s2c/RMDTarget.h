#ifndef GAME_UI_TARGETS_S2C_RMDTARGET_H
#define GAME_UI_TARGETS_S2C_RMDTARGET_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/Interaction.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: RMDTarget, a model viewer panel in s2c ("RMD"). PS2 vtable 0x4CE270: the destructor
// (0x2B83C0) stores it at +0x84; Draw is UIObjectBase's. The fields from +0x88 are Wii's from
// +0xA4, its byte flags 4-byte bools here, then Wii's less 0x1C. Names ours.
class RMDTarget : public UIObjectBase {
public:
    bool mLoaded;     // 0x88  Wii 0xA4, set when Flash asks "RMD_exists"
    int mTweenState;  // 0x8c  Wii 0xA8: 0 hidden, 1 showing, 2 shown, 3 hiding
    u32 mFilter;      // 0x90  Wii 0xAC, a button filter UnloadDialog pops
    bool mPaused;     // 0x94  Wii 0xB0: the HUD's pause is held; UnloadDialog releases it
    int mType;        // 0x98  the constructor's first argument, the kind of reward, 0 to 5
    int field_0x9c;   // 0x9c  and its second
    BString2 mTitle;      // 0xa0  Wii 0xBC, "RMD_title"
    BString2 mButtonText; // 0xa4  Wii 0xC0, "RMD_btn_text"
    f32 mTimer;           // 0xa8  Wii 0xC4: seconds left while shown; at 0 the panel hides
    bool mTimedOut;       // 0xac  Wii 0xC8, set when the timer runs out

    RMDTarget(int type, int b);                                    // 0x2B7B70
    virtual ~RMDTarget();                                          // 0x2B83C0
    virtual void SetVariable(const char *name, const char *value); // 0x2B8580
    virtual int GetVariable(const char *name);                     // 0x2C0E90, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2C0F10, a u16 *
    virtual void Update();                                         // 0x2C0FF8

    void StartShowTween(); // 0x2C1078
    void StartHideTween(); // 0x2C1148
    void UnloadDialog();   // 0x2B8AC0
    void SetupWidgets();   // 0x2B86C0, Wii's name
};

#endif
