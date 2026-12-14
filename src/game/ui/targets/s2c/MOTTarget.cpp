#include "game/ui/targets/s2c/MOTTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/simulator/core2/cXPerson.h"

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
        if (mAlarm != 0 && mAlarmLevel < 2)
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
