#ifndef GAME_UI_TARGETS_TSC6_MODTARGET_H
#define GAME_UI_TARGETS_TSC6_MODTARGET_H

#include "common/types.h"
#include "game/ui/targets/tsc5/UIObjectBaseData.h"
#include "weather/WeatherManager.h"

// Wii: MODTarget, the HUD's mood panel. Only the functions decompiled so far are declared, as
// plain member functions; the fields are only the ones they touch.
class MODTarget : public UIObjectBaseData {
public:
    u32 pad_0x80[2];  // 0x84 is UIObjectBase's vptr
    int mExists;      // 0x88  Wii +0xA4; set when the movie asks HUD_exists. Name ours.
    int mMoodShown;   // 0x8c  Wii +0xA5, a byte; the name is ours
    u32 pad_0x90[3];
    int field_0x9c;   // 0x9c  Wii +0xB0; UpdateMood counts it down to 0
    u32 pad_0xa0[2];
    int mMeterValue;  // 0xa8  Wii +0xB8, what SetMeterValue keeps. Name ours.
    int mWarningBar;  // 0xac  Wii +0xBC, the motive bar warned about or -1. Name ours.
    int mWarning;     // 0xb0  Wii +0xC0, the last SetWarning argument. Name ours.

    enum eSidePanelIcon { };

    void SetVariable(const char *a, const char *b);
    char *GetVariable(const char *name);   // 0x2F5B68
    void Update();
    void ShowMood();
    void HideMood();
    int MapBarToCatalogRating(int bar);
    void UpdateMood();                     // 0x2F6068
    int GetTimeOfDayDisplayValue();        // 0x2F5CB0
    // GetVariable calls these and UpdateMood inlines the first and third: the original
    // defined them inline between the two. The out-of-line copies are the functions; the
    // ...Inline twins are what UpdateMood inlines.
    int GetMeterDisplayValue();            // 0x2FB330
    int GetIsCloudy();                     // 0x2FB478
    int GetMoonDisplayValue();             // 0x2FB4A0
    int GetMeterDisplayValueInline();
    int GetMoonDisplayValueInline() { return GetWeatherManager()->GetMoonPhase(); }
    void SetDpadIcons(eSidePanelIcon icon); // 0x2FB5C8, empty
    void SetMeterValue(f32 value, bool a); // 0x2FB390
    void SetWarning(int bar);              // 0x2F61F8
    int GetLocalizable(const char *name);  // 0x2FB238
};

#endif
