#ifndef GAME_UI_TARGETS_S2C_AQUTARGET_H
#define GAME_UI_TARGETS_S2C_AQUTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// One of AQUTarget's 18 item slots, 0x50 bytes. Names ours.
struct AQUItem {
    int field_0x0;   // 0x00  cleared with the next two when a tween ends on a used slot
    int mUsed;       // 0x04
    int field_0x8;   // 0x08
    u8 pad_0xc[0x14];
    int mTweening;   // 0x20  cleared by "AQU_item_tween<n>"
    u8 pad_0x24[0x2c];
};

// The UI target behind Flash's "AQU" movie (PS2 only: the Wii has the strings but no class;
// the name is ours, after them). PS2 vtable 0x4CE5B8: GetLocalizable and Draw are
// UIObjectBase's.
class AQUTarget : public UIObjectBase {
public:
    u8 pad_0x88[0x48];
    bool mLoaded;        // 0xd0  set when Flash asks "AQU_exists"
    bool mShown;         // 0xd4  cleared by "AQU_hide_callback"
    bool mTweening;      // 0xd8  cleared by either callback
    u8 pad_0xdc[0x10];
    AQUItem mItems[18];  // 0xec

    virtual ~AQUTarget();                                          // 0x2958E8
    virtual void SetVariable(const char *name, const char *value); // 0x2B8E60
    virtual int GetVariable(const char *name);                     // 0x2B8F60, a char *
    virtual void Update();                                         // 0x295B58
};

#endif
