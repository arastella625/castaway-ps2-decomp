#include "game/ui/targets/tsc6/MODTarget.h"
#include "game/ui/core/UIAUDIO.h"
#include "common/EGlobal.h"
#include "base/core/ewcs.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/UIDB.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core2/cXPerson.h"
#include "weather/WeatherManager.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

// The game's copy is CELTarget's and TIRTarget's (0x4D4990); see TIRTarget.cpp.
static const char sLoaded[] = "loaded";

// The game's empty string (0x4D45F0) is shared with other files of the unity build.
static const u16 sEmpty[] = { 0 };

void MODTarget::SetVariable(const char *a, const char *b)
{
}

void MODTarget::Update()
{
}

// The panel's values as numbers for the movie. HUD_exists also tells it the target is loaded.
int MODTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x20);
    value[0] = 0;
    if (UIObjectBase::varcmp("HUD_meter", name)) {
        int v = GetMeterDisplayValue();
        Sprintf(value, "%d", v);
    } else if (UIObjectBase::varcmp("HUD_tod", name)) {
        int v = GetTimeOfDayDisplayValue();
        Sprintf(value, "%d", v);
    } else if (UIObjectBase::varcmp("HUD_cloudy", name)) {
        // BUG: the "1" or "0" goes to %d, so the movie gets the string's address.
        int cloudy = GetIsCloudy();
        Sprintf(value, "%d", cloudy ? "1" : "0");
    } else if (UIObjectBase::varcmp("HUD_moon", name)) {
        int v = GetMoonDisplayValue();
        Sprintf(value, "%d", v);
    } else if (strcmp("HUD_exists", name) == 0) {
        mExists = 1;
        strcpy(value, sLoaded);
        SetDpadIcons((eSidePanelIcon)0);
    }
    strlen(value);
    return (int)value;
}

MODTarget::~MODTarget()
{
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x3a);
    UIObjectBaseClean();
}

void MODTarget::ShowMood()
{
    _globals.mAptViewer->NewCallFunction("hudShow", 0, 0, 0);
    mMoodShown = 1;
}

void MODTarget::HideMood()
{
    _globals.mAptViewer->NewCallFunction("hudHide", 0, 0, 0);
    mMoodShown = 0;
}

// The mood panel's eight bars in catalog rating order; anything else is rating 14.
int MODTarget::MapBarToCatalogRating(int bar)
{
    switch (bar) {
    case 0:
        return 0x11;
    case 1:
        return 3;
    case 2:
        return 2;
    case 3:
        return 0;
    case 4:
        return 5;
    case 5:
        return 4;
    case 6:
        return 1;
    case 7:
        return 6;
    }
    return 0xe;
}

// A motive bar below 0x12 shows its red icon and turns the warning on; anything else blanks the
// icon and turns it off.
void MODTarget::SetWarning(int bar)
{
    if (mWarning == bar)
        return;
    mWarning = bar;
    if (bar >= 0 && bar < 0x12) {
        mWarningBar = bar;
        int rating = MapBarToCatalogRating(bar);
        Install2DObject("HUD_warning_icon", UISimulatorSupport::RedMotiveShaderIDs[rating], 0);
        _globals.mAptViewer->NewCallFunction("hudResetWarning", 0, 0, 1, "1");
    } else {
        mWarningBar = -1;
        Install2DObject("HUD_warning_icon", UIObjectBase::get_blank_shader_id(), 0);
        _globals.mAptViewer->NewCallFunction("hudResetWarning", 0, 0, 1, "0");
    }
}

// HUD_warning_text is the motive warning while one is shown.
int MODTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (strcmp("HUD_warning_text", name) == 0) {
        if (mWarningBar == -1) {
            ewcscpy(text, sEmpty);
        } else {
            ELocString warning = _globals.GetNewUIString("motive_warning", 0);
            ewcscpy(text, warning);
        }
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}

// The selected Sim's mood motive (index 3), from -100..100 to 0..100.
int MODTarget::GetMeterDisplayValue()
{
    if (_globals.mPlayerPerson != 0)
        SetMeterValue((_globals.mPlayerPerson->GetMotive(3) + 100.0f) * 0.5f, false);
    return mMeterValue;
}

inline int MODTarget::GetMeterDisplayValueInline()
{
    if (_globals.mPlayerPerson != 0)
        SetMeterValue((_globals.mPlayerPerson->GetMotive(3) + 100.0f) * 0.5f, false);
    return mMeterValue;
}

// Cloud levels 1 and 2 count as cloudy.
int MODTarget::GetIsCloudy()
{
    int cloudy = 0;
    int level = GetWeatherManager()->GetCloudLevel();
    if (level != 0)
        if (level >= 0)
            if (level < 3)
                cloudy = 1;
    return cloudy;
}

int MODTarget::GetMoonDisplayValue()
{
    return GetWeatherManager()->GetMoonPhase();
}

void MODTarget::SetDpadIcons(eSidePanelIcon icon)
{
}

// The values UpdateMood last sent to the movie. Wii: UpdateMood's static locals lastTime,
// lastMeter and lastMoon; here globals with our names, so the rebuild can place them.
extern int gModLastTime;  // 0x49A6D4
extern int gModLastMeter; // 0x49A6D8
extern int gModLastMoon;  // 0x49A6DC

// While the panel shows, sends the clock, the mood meter and the moon phase to the movie when
// they change; the meter also goes to the UI database.
void MODTarget::UpdateMood()
{
    if (mMoodShown) {
        if (field_0x9c > 0)
            field_0x9c--;
        if (GetSimulator() != 0) {
            int time = GetTimeOfDayDisplayValue();
            if (time != gModLastTime) {
                gModLastTime = time;
                char text[8];
                Sprintf(text, "%d", time);
                _globals.mAptViewer->NewCallFunction("hudTod", 0, 0, 1, text);
            }
            int meter = GetMeterDisplayValueInline();
            if (meter != gModLastMeter) {
                gModLastMeter = meter;
                char text[8];
                Sprintf(text, "%d", meter);
                _globals.mAptViewer->NewCallFunction("hudMeter", 0, 0, 1, text);
                UIDB::UIDBSetInt("MoodMeter", meter);
            }
            int moon = GetMoonDisplayValueInline();
            if (moon != gModLastMoon) {
                gModLastMoon = moon;
                char text[8];
                Sprintf(text, "%d", moon);
                _globals.mAptViewer->NewCallFunction("hudMoon", 0, 0, 1, text);
            }
        }
    }
}

// The meter has sixteen steps. The Wii scales by a product and a quotient; the PS2 multiplies
// by 0.16 and rounds. A sound plays when the meter falls to 0, at most every ten updates.
void MODTarget::SetMeterValue(f32 value, bool a)
{
    int meter = (int)(value * 0.16f + 0.5f);
    if (meter < 0)
        meter = 0;
    else if (meter > 15)
        meter = 15;
    if (meter != mMeterValue) {
        if (field_0x9c <= 0 && a) {
            if (mMeterMuted)
                mMeterMuted = 0;
            else if (meter < 1)
                UIAUDIO::Instance()->PlaySound(0x968C0A16);
            field_0x9c = 10;
        }
        mMeterValue = meter;
    }
}

int MODTarget::IsMoodActive()
{
    return mMoodShown;
}

void MODTarget::RelationshipChangeOccured()
{
    mRelationshipChanged = 1;
}

void MODTarget::RestoreLastDPadVisualState()
{
}

void MODTarget::SetTextButtonPressed(bool pressed)
{
}

// The time of day in 5-minute steps, 0 to 287: the simulator's clock on a lot, else the
// weather's while it runs and rain is forced.
int MODTarget::GetTimeOfDayDisplayValue()
{
    WeatherManager *weather = GetWeatherManager();
    cSimulator *simulator = GetSimulator();
    int minute = 0;
    int hour = 0;
    if (simulator && _globals.mHouse) {
        minute = simulator->GetGlobal(5);
        hour = simulator->GetGlobal(0);
    } else if (weather) {
        if (!weather->IsSuspended() && weather->IsForceRain()) {
            hour = weather->mCurrentHour + GameTime::EpochHour;
            minute = weather->mCurrentMinute + GameTime::EpochMinute;
        }
    }
    minute += hour * 60;
    return (int)((u32)minute / 5) % 288;
}

#ifdef NON_MATCHING
// Every word matches. Parked because it holds the constant of a pointer to a member function, which
// the rebuild accepts only by an exception.
MODTarget::MODTarget()
    : mMoodShown(0), field_0x90(0), field_0x94(0), mMeterMuted(1), mRelationshipChanged(0),
      mMeterValue(8), mWarningBar(-1), mWarning(-1)
{
    UI_OBJECT_FUNCTORS(MODTarget);
    mBankName = "MODTarget";
    UIObjectBaseInit();
    field_0x9c = 0;
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    InstallGetVariableCommand("HUD_exists");
    InstallGetVariableCommand("HUD_meter");
    InstallGetVariableCommand("HUD_tod");
    InstallGetVariableCommand("HUD_cloudy");
    InstallGetVariableCommand("HUD_moon");
    InstallGetLocalizableCommand("HUD_warning_text");
    Install2DObject("HUD_warning_icon", get_blank_shader_id(), 0);
    if (mEnabled) {
        mUserDrawFunctor = new UIUserDrawCBTable::Functor(0);
        *mUserDrawFunctor =
            makeFunctor((UIUserDrawCBTable::Functor *)0, *this, &MODTarget::DrawMoodHeadCallback);
        mUserDrawTable->InstallEntry("HUD_icon", mUserDrawFunctor, mBankName);
    }
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x3a);
}
#endif
