#ifndef GAME_UI_TARGETS_S2C_MDITARGET_H
#define GAME_UI_TARGETS_S2C_MDITARGET_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/Interaction.h"
#include "game/statemachine/UIObjectBase.h"

// The two strings MDITarget shows; the struct and its names are ours (Wii: +0 and +4 of what
// MDITarget's +0xA4 points at).
struct MDIText {
    BString2 mBody;  // 0x00  "MDI_body"
    BString2 mTitle; // 0x04  "MDI_title"
};

// Wii: MDITarget, a modal dialog in s2c ("MDI"). PS2 vtable 0x4CE2B0: Draw is UIObjectBase's.
// The fields are Wii's from +0xA4, with the byte flags as 4-byte bools. Names ours.
class MDITarget : public UIObjectBase {
public:
    MDIText *mText;   // 0x88  Wii 0xA4
    u32 pad_0x8c;
    int mBoxHeight;   // 0x90  Wii 0xAC, Flash's "MDI_swf_boxHeight1"
    bool mLoaded;     // 0x94  Wii 0xB0, set when Flash asks "MDI_exists"
    bool mShown;      // 0x98  Wii 0xB1, cleared by "MDI_hide_callback"
    bool mTweening;   // 0x9c  Wii 0xB2, cleared by either callback

    virtual ~MDITarget();                                          // 0x2A9F28
    virtual void SetVariable(const char *name, const char *value); // 0x2BDF10
    virtual int GetVariable(const char *name);                     // 0x2AA078, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2BDFA0, a u16 *
    virtual void Update();                                         // 0x2AA1E0
};

#endif
