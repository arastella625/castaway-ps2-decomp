#include "game/ui/targets/s2c/MOTTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIScreenManager.h"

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
