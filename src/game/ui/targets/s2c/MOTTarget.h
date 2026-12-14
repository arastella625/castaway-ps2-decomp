#ifndef GAME_UI_TARGETS_S2C_MOTTARGET_H
#define GAME_UI_TARGETS_S2C_MOTTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIReflow.h"

// Wii: MOTTarget, the motives panel in s2c ("MOT"). PS2 vtable 0x4CE330: the destructor
// (0x2AB528) stores it at +0x84; Draw is UIObjectBase's. The byte flags of the Wii (from
// +0xA4) are 4-byte bools here. Names ours.
class MOTTarget : public UIObjectBase {
public:
    bool mExists;        // 0x88  Wii 0xA4, set when Flash asks "MOT_exists"
    bool mShown;         // 0x8c  Wii 0xA5, cleared by "MOT_hide_callback"
    bool mLoaded;        // 0x90  Wii 0xA6, set by "MOT_loaded"
    bool mTextTweening;  // 0x94  Wii 0xA7
    bool mWantTextShown; // 0x98  Wii 0xA8: Update tweens the short text to match it
    bool mTextShown;     // 0x9c  Wii 0xA9
    u8 pad_0xa0[0x3c];
    int mAlarmLevel;     // 0xdc  Wii 0xE8: the alarm icon shows below 2
    u8 pad_0xe0[0x80];
    bool mTweening;      // 0x160 Wii 0x16C
    bool mWantShown;     // 0x164 Wii 0x16D: Update tweens the panel to match it
    int mAlarm;          // 0x168 Wii 0x170
    u32 pad_0x16c;
    UIReflow mReflow;    // 0x170 Wii 0x178

    virtual ~MOTTarget();                                          // 0x2AB528
    virtual void SetVariable(const char *name, const char *value); // 0x2BE570
    virtual int GetVariable(const char *name);                     // 0x2BE660, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2AB6B8, a u16 *
    virtual void Update();                                         // 0x2AB808
};

#endif
