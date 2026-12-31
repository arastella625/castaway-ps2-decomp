#ifndef GAME_UI_TARGETS_TSC6_MODTARGET_H
#define GAME_UI_TARGETS_TSC6_MODTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"
#include "weather/WeatherManager.h"

// Wii: MODTarget, the HUD's mood panel. PS2 vtable 0x4D61F8: the destructor stores it; Draw is
// UIObjectBase's. The fields are only the ones the functions decompiled so far touch.
class MODTarget : public UIObjectBase {
public:
    int mExists;      // 0x88  Wii +0xA4; set when the movie asks HUD_exists. Name ours.
    int mMoodShown;   // 0x8c  Wii +0xA5, a byte; the name is ours
    int field_0x90;   // 0x90  cleared by the constructor, as 0x94
    int field_0x94;   // 0x94
    u32 pad_0x98;
    int field_0x9c;   // 0x9c  Wii +0xB0; UpdateMood counts it down to 0, SetMeterValue sets 10
    int mMeterMuted;  // 0xa0  Wii +0xB4, a byte: SetMeterValue skips one sound and clears it.
                      //       Name ours.
    int mRelationshipChanged; // 0xa4  RelationshipChangeOccured sets it. Name ours.
    int mMeterValue;  // 0xa8  Wii +0xB8, what SetMeterValue keeps. Name ours.
    int mWarningBar;  // 0xac  Wii +0xBC, the motive bar warned about or -1. Name ours.
    int mWarning;     // 0xb0  Wii +0xC0, the last SetWarning argument. Name ours.

    enum eSidePanelIcon { };

    MODTarget();                           // 0x2F53F0
    virtual ~MODTarget();                  // 0x2F5A18
    virtual void SetVariable(const char *a, const char *b);
    virtual int GetVariable(const char *name); // 0x2F5B68, a char *
    virtual void Update();
    void ShowMood();
    void HideMood();
    int MapBarToCatalogRating(int bar);
    void UpdateMood();                     // 0x2F6068
    int GetTimeOfDayDisplayValue();        // 0x2F5CB0
    // Wii's name. Draws the head of the player's Sim where the movie has the HUD_icon clip.
    void DrawMoodHeadCallback(class ERC *rc, struct structDrawCBparams *params); // 0x2F5D98
    // GetVariable calls these and UpdateMood inlines the first and third: the original
    // defined them inline between the two. The out-of-line copies are the functions; the
    // ...Inline twins are what UpdateMood inlines.
    int GetMeterDisplayValue();            // 0x2FB330
    int GetIsCloudy();                     // 0x2FB478
    int GetMoonDisplayValue();             // 0x2FB4A0
    int GetMeterDisplayValueInline();
    int GetMoonDisplayValueInline() { return GetWeatherManager()->GetMoonPhase(); }
    int IsMoodActive();                     // 0x2FB540
    void RelationshipChangeOccured();       // 0x2FB5B8
    void RestoreLastDPadVisualState();      // 0x2FB5D0, empty
    void SetTextButtonPressed(bool pressed); // 0x2FB5D8, empty
    void SetDpadIcons(eSidePanelIcon icon); // 0x2FB5C8, empty
    void SetMeterValue(f32 value, bool a); // 0x2FB390
    void SetWarning(int bar);              // 0x2F61F8
    virtual int GetLocalizable(const char *name); // 0x2FB238, a u16 *
};

#endif
