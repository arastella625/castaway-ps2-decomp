#ifndef GAME_UI_TARGETS_S2C_MOTTARGET_H
#define GAME_UI_TARGETS_S2C_MOTTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIReflow.h"

// Wii: MOTTarget, the motives panel in s2c ("MOT"). PS2 vtable 0x4CE330: the destructor
// (0x2AB528) stores it at +0x84; Draw is UIObjectBase's. The byte flags of the Wii (from
// +0xA4) are 4-byte bools here. Names ours.
class cXPerson;

class MOTTarget : public UIObjectBase {
public:
    bool mExists;        // 0x88  Wii 0xA4, set when Flash asks "MOT_exists"
    bool mShown;         // 0x8c  Wii 0xA5, cleared by "MOT_hide_callback"
    bool mLoaded;        // 0x90  Wii 0xA6, set by "MOT_loaded"
    bool mTextTweening;  // 0x94  Wii 0xA7
    bool mWantTextShown; // 0x98  Wii 0xA8: Update tweens the short text to match it
    bool mTextShown;     // 0x9c  Wii 0xA9
    // Eight bars. The constructor sets the first two arrays to what ReadMotiveBar says, the
    // third to 0x16 and the rest to 0. Names ours.
    int mTargetLevels[8]; // 0xa0
    int mBarLevels[8];    // 0xc0  Wii 0xCC; the alarm icon shows while the last is below 2
    int mBarColours[8];   // 0xe0
    int field_0x100[8];   // 0x100
    int mBarValues[8];   // 0x120 Wii 0x12C: the motive each bar last showed, -100 to 100
    int mBarTrends[8];   // 0x140 Wii 0x14C: 0 steady, 1 rising, 2 falling
    bool mTweening;      // 0x160 Wii 0x16C
    bool mWantShown;     // 0x164 Wii 0x16D: Update tweens the panel to match it
    cXPerson *mPerson;   // 0x168 Wii 0x170: the Sim whose motives are shown
    bool mPersonChanged; // 0x16c
    UIReflow mReflow;    // 0x170 Wii 0x178
    int mNumUnlocked;    // 0x188 what CountUnlockedMotives said. Name ours.
    bool field_0x18c;    // 0x18c

    MOTTarget();                                                   // 0x2AAD38
    virtual ~MOTTarget();                                          // 0x2AB528
    virtual void SetVariable(const char *name, const char *value); // 0x2BE570
    virtual int GetVariable(const char *name);                     // 0x2BE660, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2AB6B8, a u16 *
    virtual void Update();                                         // 0x2AB808

    void ShowMotives();                        // 0x2AB9F0, Wii's name
    void UpdateMotiveBars(bool force);         // 0x2ABBE0
    bool HideMotives();                        // 0x2BE790, whether they were shown
    int ReadMotiveBar(int bar);                // 0x2BE7A0
    void ResetRealMotiveValues();              // 0x2BE8D0
    void SelectedPersonChanged(cXPerson *person); // 0x2BE960
    void SetTextButtonPressed(bool pressed);   // 0x2BE970
    int MapMotiveIDFromBar(int bar);           // 0x2BE978
    inline int MapMotiveIDFromBarInline(int bar);
    int CountUnlockedMotives();                // 0x2BE9E8
};

#endif
