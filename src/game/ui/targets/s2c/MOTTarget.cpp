#include "game/ui/targets/s2c/MOTTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "common/EGlobal.h"
#include "game/GameData.h"
#include "game/simulator/core/Lot.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ui/targets/tsc6/MODTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

// Moves the panel off screen (x 900) before unloading it.
MOTTarget::~MOTTarget()
{
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("MOT");
    mReflow.Reflow_X(900);
    mReflow.SubmitReflowBlock();
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x3b);
    UIObjectBaseClean();
}

// The eight bars' motives, as cXPerson numbers them.
inline int MOTTarget::MapMotiveIDFromBarInline(int bar)
{
    switch (bar) {
    case 0:
        return 14;
    case 1:
        return 9;
    case 2:
        return 8;
    case 3:
        return 7;
    case 4:
        return 15;
    case 5:
        return 5;
    case 6:
        return 6;
    case 7:
        return 13;
    }
    return 0;
}

// Up here so that its jump table and MapMotiveIDFromBar's don't end up side by side:
// rebuild.py reads a table to the first word that isn't a pointer into the code.
int MOTTarget::CountUnlockedMotives()
{
    int count = 0;
    for (int i = 0; i < 8; i++) {
        if (UISimulatorSupport::IsMotiveUnlocked(MapMotiveIDFromBarInline(i)))
            count++;
    }
    return count;
}

void MOTTarget::SetVariable(const char *name, const char *value)
{
    if (strcmp("MOT_text_show_callback", name) == 0) {
        mTextTweening = false;
        mTextShown = true;
    } else if (strcmp("MOT_text_hide_callback", name) == 0) {
        mReflow.ResetVisibility("MOT_short_text_container", false);
        mTextTweening = false;
        mTextShown = false;
    } else if (strcmp("MOT_show_callback", name) == 0) {
        mTweening = false;
    } else if (strcmp("MOT_hide_callback", name) == 0) {
        mTweening = false;
        mReflow.ResetVisibility("MOT", false);
        mShown = false;
    } else if (strcmp("MOT_loaded", name) == 0) {
        mLoaded = true;
    }
}

// String arrays, not literals: strcpy from a literal is expanded inline, and the game calls it.
static const char sLoaded[] = "loaded";
static const char sZero[] = "0";
static const char sOne[] = "1";

// The side panel is 390 by 0 (the Wii's is 335 by 87).
int MOTTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (strcmp("MOT_exists", name) == 0) {
        mExists = true;
        strcpy(result, sLoaded);
    } else if (strcmp("MOT_bkg_sidePanelHeight", name) == 0) {
        Sprintf(result, "%d", 390);
    } else if (strcmp("MOT_bkg_sidePanelWidth", name) == 0) {
        Sprintf(result, "%d", 0);
    } else if (strcmp("MOT_icon_alarm", name) == 0) {
        strcpy(result, sZero);
        if (mPerson != 0 && mBarLevels[7] < 2)
            strcpy(result, sOne);
    }
    strlen(result);
    return (int)result;
}
// The seventh icon's text names the player's bed by the Sim's type, as Wii does: 2 scratch,
// 3 and 4 chew, anything else (and no player yet) room.
int MOTTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (strcmp("MOT_icon_text7", name) == 0) {
        if (_globals.mPlayerPerson) {
            switch (_globals.mPlayerPerson->GetSimType()) {
            case 2:
                ewcscpy(text, _globals.GetNewUIString("scratch", 0));
                break;
            case 3:
            case 4:
                ewcscpy(text, _globals.GetNewUIString("chew", 0));
                break;
            case 0:
            default:
                ewcscpy(text, _globals.GetNewUIString("room", 0));
                break;
            }
        } else {
            ewcscpy(text, _globals.GetNewUIString("room", 0));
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


// The panel, then its short text, each tweened (250 ms) toward what was asked; the callbacks
// clear the tweening flags. Same shape as FCMTarget::Update.
void MOTTarget::Update()
{
    if (!mExists || !mLoaded)
        return;
    if (!mTweening) {
        if (mWantShown) {
            if (!mShown) {
                mReflow.OpenReflowBlock();
                mReflow.Reflow_Id("MOT");
                mReflow.Reflow_Visibility(true);
                mReflow.SubmitReflowBlock();
                mReflow.OpenTweenBlock("MOT", 250, 0, "MOT_show_callback");
                mReflow.Tween_Alpha(0xff);
                mReflow.SubmitTweenBlock();
                mTweening = true;
                mShown = true;
            }
        } else if (mShown) {
            mReflow.OpenTweenBlock("MOT", 250, 0, "MOT_hide_callback");
            mReflow.Tween_Alpha(0);
            mReflow.SubmitTweenBlock();
            mTweening = true;
        }
    }
    if (mWantTextShown == mTextShown || mTextTweening)
        return;
    if (mWantTextShown) {
        mReflow.ResetVisibility("MOT_short_text_container", true);
        mReflow.ResetFontSizeOverride("MOT_PopUpText7", 0xe);
        mReflow.OpenTweenBlock("MOT_short_text_container", 250, 0, "MOT_text_show_callback");
        mReflow.Tween_Alpha(0xff);
        mReflow.SubmitTweenBlock();
    } else {
        mReflow.OpenTweenBlock("MOT_short_text_container", 250, 0, "MOT_text_hide_callback");
        mReflow.Tween_Alpha(0);
        mReflow.SubmitTweenBlock();
    }
    mTextTweening = true;
}

bool MOTTarget::HideMotives()
{
    bool shown = mWantShown;
    mWantShown = false;
    mWantTextShown = false;
    return shown;
}

void MOTTarget::SelectedPersonChanged(cXPerson *person)
{
    mPersonChanged = true;
}

void MOTTarget::SetTextButtonPressed(bool pressed)
{
    mWantTextShown = pressed;
}

extern "C" float floorf(float value); // 0x35D708

// The bar's level, 0 to 10, from a motive of -100 to 100 rounded to the nearest twentieth. The
// bar's trend arrow changes only when the motive has moved by 4 or more since the last change.
int MOTTarget::ReadMotiveBar(int bar)
{
    int level = 0;
    cXPerson *person = mPerson;
    if (person) {
        int value = (int)person->GetMotive(MapMotiveIDFromBar(bar));
        int change = value - mBarValues[bar];
        if (abs(change) >= 4) {
            if (change < 0)
                mBarTrends[bar] = 2;
            else
                mBarTrends[bar] = 1;
            mBarValues[bar] = value;
        } else {
            mBarTrends[bar] = 0;
        }
        float scaled = (value + 100.0f) * 0.05f;
        float whole = floorf(scaled);
        level = (int)scaled;
        if (scaled - whole > 0.5f)
            level++;
        if (level > 10)
            level = 10;
        if (level < 0)
            level = 0;
    }
    return level;
}

int MOTTarget::MapMotiveIDFromBar(int bar)
{
    return MapMotiveIDFromBarInline(bar);
}

void MOTTarget::ResetRealMotiveValues()
{
    cXPerson *person = mPerson;
    if (person) {
        for (int i = 0; i < 8; i++) {
            mBarValues[i] = (int)person->GetMotive(MapMotiveIDFromBar(i));
            mBarTrends[i] = 0;
        }
    }
}

// Sizes the panel for the unlocked motives and stacks their icons and bars, 38 pixels each,
// so that the last one is always at the same height.
void MOTTarget::ShowMotives()
{
    mWantShown = true;
    int y = 0x130;
    int height = 0x72;
    for (int i = 0; i < 8; i++) {
        if (UISimulatorSupport::IsMotiveUnlocked(MapMotiveIDFromBar(i))) {
            y -= 38;
            height += 38;
        }
    }
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("MOT_bkg");
    mReflow.Reflow_H(height);
    mReflow.Reflow_Y(y - 25);
    mReflow.SubmitReflowBlock();
    for (int bar = 0; bar < 8; bar++) {
        char name[256];
        int motive = MapMotiveIDFromBar(bar);
        mReflow.OpenReflowBlock();
        if (UISimulatorSupport::IsMotiveUnlocked(motive)) {
            Sprintf(name, "MOT_icon%d", bar);
            mReflow.Reflow_Id(name);
            mReflow.Reflow_Y(y);
            mReflow.Reflow_Visibility(true);
            Sprintf(name, "MOT_bar%d", bar);
            mReflow.Reflow_Id(name);
            mReflow.Reflow_Y(y - 15);
            mReflow.Reflow_Visibility(true);
            y += 38;
        } else {
            Sprintf(name, "MOT_icon%d", bar);
            mReflow.Reflow_Id(name);
            mReflow.Reflow_Visibility(false);
            Sprintf(name, "MOT_bar%d", bar);
            mReflow.Reflow_Id(name);
            mReflow.Reflow_Visibility(false);
        }
        mReflow.SubmitReflowBlock();
    }
}

inline void H2DTarget::MOTInWarning(int bar) const
{
    if (mMood)
        mMood->SetWarning(bar);
}

// A macro: the game works the difference out on each side of the test.
#define ABS(x) ((x) < 0 ? -(x) : (x))

// Moves each bar a step towards its motive, or straight to it when the Sim changed or it is far
// off, and warns the mood panel about the lowest motive.
// Not matched: 1 of 264 words. Where the level hasn't changed the game copies base's 0 into step
// (move a3, a2) and this build loads 0 again. Tried: step = base, both chained in either order and
// place, 0 written twice, long, s16, u32 and bool types, and a named zero.
#ifdef NON_MATCHING
void MOTTarget::UpdateMotiveBars(bool force)
{
    if (force)
        field_0x18c = force;
    if (!mExists || !mShown)
        return;
    if (!GetSimulator() || GetSimulator()->IsPausedAtAllOutOfLine())
        return;
    bool changed = false;
    cXPerson *person = _globals.mPlayerPerson;
    if (!person)
        return;
    if (person != mPerson || mPersonChanged || field_0x18c) {
        mPerson = person;
        changed = true;
        mPersonChanged = false;
        for (int i = 0; i < 8; i++)
            field_0x100[i] = 0;
        ResetRealMotiveValues();
        mReflow.ResetSwfFileName("MOT_icon7", "s2c_comp_room.swf");
    }
    for (int i = 0; i < 8; i++) {
        if (field_0x100[i] != 0 && !field_0x18c) {
            field_0x100[i]--;
        } else {
            field_0x100[i] = 4;
            mTargetLevels[i] = ReadMotiveBar(i);
            int base = 0;
            int step;
            if (mTargetLevels[i] == mBarLevels[i]) {
                step = base;
                base = 0x16;
                if (mBarTrends[i] == 0)
                    field_0x100[i] = 0;
                else if (mBarTrends[i] == 2)
                    base = 0xB;
                else if (mBarTrends[i] == 1)
                    base = 0;
            } else if (mTargetLevels[i] > mBarLevels[i]) {
                step = 1;
            } else {
                step = -1;
                base = 0xB;
            }
            if (changed || mTargetLevels[i] == 0 || ABS(mTargetLevels[i] - mBarLevels[i]) >= 4) {
                field_0x100[i] = 0;
                base = 0x16;
                mBarLevels[i] = mTargetLevels[i];
            } else {
                mBarLevels[i] += step;
            }
            int colour = base + mBarLevels[i];
            if (mShown && (colour != mBarColours[i] || field_0x18c)) {
                char name[64];
                char animation[64];
                mBarColours[i] = colour;
                Sprintf(name, "MOT_bar%1d", i);
                Sprintf(animation, "a%d", colour);
                mReflow.OpenReflowBlock();
                mReflow.Reflow_Id(name);
                mReflow.Reflow_SwfAnimation(animation);
                Sprintf(name, "MOT_icon%1d", i);
                mReflow.Reflow_Id(name);
                if (mBarLevels[i] < 2)
                    mReflow.Reflow_SwfAnimation("a1");
                else
                    mReflow.Reflow_SwfAnimation("a0");
                mReflow.SubmitReflowBlock();
            }
        }
    }
    field_0x18c = false;
    if (_gd.mHud) {
        int lowest = 99;
        int bar = -1;
        for (int i = 0; i < 8; i++) {
            if (UISimulatorSupport::IsMotiveUnlocked(MapMotiveIDFromBar(i)) && mTargetLevels[i] < lowest) {
                lowest = mTargetLevels[i];
                bar = i;
            }
        }
        if (lowest < 2)
            _gd.mHud->MOTInWarning(bar);
        else
            _gd.mHud->MOTInWarning(-1);
    }
    if (mNumUnlocked != CountUnlockedMotives()) {
        ShowMotives();
        mNumUnlocked = CountUnlockedMotives();
    }
}
#endif

MOTTarget::MOTTarget()
    : mExists(false), mShown(false), mLoaded(false), mTweening(false), mWantShown(false),
      field_0x18c(true)
{
    UI_OBJECT_FUNCTORS(MOTTarget);
    mBankName = "MOTTarget";
    UIObjectBaseInit();
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    InstallGetVariableCommand("MOT_exists");
    InstallGetVariableCommand("MOT_bkg_sidePanelHeight");
    InstallGetVariableCommand("MOT_bkg_sidePanelWidth");
    InstallGetVariableCommand("MOT_icon_alarm");
    InstallSetVariableCommand("MOT_show_callback");
    InstallSetVariableCommand("MOT_hide_callback");
    InstallSetVariableCommand("MOT_text_show_callback");
    InstallSetVariableCommand("MOT_text_hide_callback");
    InstallSetVariableCommand("MOT_loaded");
    InstallGetLocalizableCommand("MOT_icon_text7");
    Install2DObject("MOT_textBG0", 0x94FCBA6B, 0);
    Install2DObject("MOT_textBG1", 0x94FCBA6B, 0);
    Install2DObject("MOT_textBG2", 0x94FCBA6B, 0);
    Install2DObject("MOT_textBG3", 0x94FCBA6B, 0);
    Install2DObject("MOT_textBG4", 0x94FCBA6B, 0);
    Install2DObject("MOT_textBG5", 0x94FCBA6B, 0);
    Install2DObject("MOT_textBG6", 0x94FCBA6B, 0);
    Install2DObject("MOT_textBG7", 0x94FCBA6B, 0);
    mTextShown = false;
    mWantTextShown = false;
    mTextTweening = false;
    mPersonChanged = true;
    mPerson = 0;
    for (int i = 0; i < 8; i++) {
        mBarLevels[i] = mTargetLevels[i] = ReadMotiveBar(i);
        field_0x100[i] = 0;
        mBarColours[i] = 0x16;
        mBarTrends[i] = 0;
        mBarValues[i] = 0;
    }
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x3B);
    mNumUnlocked = CountUnlockedMotives();
    UpdateMotiveBars(true);
}
