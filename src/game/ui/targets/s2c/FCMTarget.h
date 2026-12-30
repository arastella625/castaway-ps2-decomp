#ifndef GAME_UI_TARGETS_S2C_FCMTARGET_H
#define GAME_UI_TARGETS_S2C_FCMTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIReflow.h"

// Wii: FCMTarget, the fire code meter. PS2 vtable 0x4CE560: the destructor (0x29B1C8) stores
// it at +0x84, and the slots are UIObjectBase's with Draw inherited. The fields from +0x88 are
// Wii's from +0xA4: seven byte flags that are 4-byte bools here, then 0x8 less. Names ours.
class FCMTarget : public UIObjectBase {
public:
    bool mLoaded;      // 0x88  set when Flash asks "FCM_exists"
    bool mShown;       // 0x8c  the meter has faded in
    bool mTweening;    // 0x90  a fade is running; the callbacks clear it
    bool mWantShown;   // 0x94  Wii 0xA7: Update fades the meter in while it is set
    bool mFireTween;   // 0x98  Wii 0xA8
    bool mFireTween2;  // 0x9c  Wii 0xA9
    bool mZenith;      // 0xa0  Wii 0xAA, cleared by "tween_zenith_FCM"
    int mTargetLevel;  // 0xa4  Wii 0xAC, SetMeterHeight's level, 0 to 100
    int mLevel;        // 0xa8  Wii 0xB0, GetFireCodeMeterLevel at the last show
    UIReflow mReflow;  // 0xac

    FCMTarget();                                                   // 0x29ABA8
    virtual ~FCMTarget();                                          // 0x29B1C8
    virtual void SetVariable(const char *name, const char *value); // 0x2BAB50
    virtual int GetVariable(const char *name);                     // 0x2BAC28, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2BACA8, a u16 *
    virtual void Update();                                         // 0x2BAD28

    void UpdateFireCodeMeter(); // 0x29B480, the name list's second ShowFireCodeMeter
    void ShowFireCodeMeter();   // 0x29B320
    void HideFireCodeMeter();   // 0x2BAE08
    int GetFireCodeMeterLevel(); // 0x2BAE10, 0 to 100
    void SetMeterHeight(int level); // 0x2BAE40
};

#endif
