#ifndef GAME_UI_TARGETS_TSC6_MODTARGET_H
#define GAME_UI_TARGETS_TSC6_MODTARGET_H

#include "common/types.h"
#include "game/ui/targets/tsc5/UIObjectBaseData.h"

// Wii: MODTarget, the HUD's mood panel. Only the functions decompiled so far are declared, as
// plain member functions; the fields are only the ones they touch.
class MODTarget : public UIObjectBaseData {
public:
    u32 pad_0x80[3];
    int mMoodShown;   // 0x8c  Wii +0xA5, a byte; the name is ours
    u32 pad_0x90[3];
    int field_0x9c;   // 0x9c  Wii +0xB0; UpdateMood counts it down to 0
    u32 pad_0xa0[2];
    int mMeterValue;  // 0xa8  Wii +0xB8, what SetMeterValue keeps. Name ours.
    int mWarningBar;  // 0xac  Wii +0xBC, the motive bar warned about or -1. Name ours.
    int mWarning;     // 0xb0  Wii +0xC0, the last SetWarning argument. Name ours.

    void SetVariable(const char *a, const char *b);
    void Update();
    void ShowMood();
    void HideMood();
    int MapBarToCatalogRating(int bar);
    void UpdateMood();                     // 0x2F6068
    int GetTimeOfDayDisplayValue();        // 0x2F5CB0
    // Wii keeps these two as functions; PS2 inlines them (MODTarget.cpp has the bodies).
    int GetMeterDisplayValue();
    int GetMoonDisplayValue();
    void SetMeterValue(f32 value, bool a); // 0x2FB390
    void SetWarning(int bar);              // 0x2F61F8
    int GetLocalizable(const char *name);  // 0x2FB238
};

#endif
