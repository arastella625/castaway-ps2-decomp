#include "game/ui/targets/s2c/FCMTarget.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/ui/core/UIQDTarget.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIScreenManager.h"

// Wii: ewcslen__FPCUs (base/core).

FCMTarget::~FCMTarget()
{
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x3f);
    UIObjectBaseClean();
}

void FCMTarget::SetVariable(const char *name, const char *value)
{
    if (strcmp("show_callback_FCM", name) == 0) {
        mTweening = false;
    } else if (strcmp("hide_callback_FCM", name) == 0) {
        mTweening = false;
        mReflow.ResetVisibility("FCM", false);
        mShown = false;
    } else if (strcmp("tween_zenith_FCM", name) == 0) {
        mZenith = false;
    } else if (varcmp("show_fire_tween_FCM", name)) {
        mFireTween = false;
        mFireTween2 = true;
    } else if (varcmp("hide_fire_tween_FCM", name)) {
        mFireTween = false;
        mFireTween2 = false;
    }
}

// A string array, not a literal: strcpy from a literal is expanded inline, and the game calls it.
static const char sLoaded[] = "loaded";

int FCMTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (strcmp("FCM_exists", name) == 0) {
        mLoaded = true;
        strcpy(result, sLoaded);
    }
    strlen(result);
    return (int)result;
}

// The FCM has no strings of its own: an empty buffer goes through the quickdata substitution
// and comes back as a copy of the right size.
int FCMTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}

void FCMTarget::Update()
{
    if (!mLoaded || mTweening)
        return;
    if (mWantShown) {
        if (!mShown) {
            mReflow.OpenTweenBlock("FCM", 100, 0, "show_callback_FCM");
            mReflow.Tween_Alpha(0xff);
            mReflow.SubmitTweenBlock();
            mTweening = true;
            mShown = true;
        }
    } else if (mShown) {
        mReflow.OpenTweenBlock("FCM", 100, 0, "hide_callback_FCM");
        mReflow.Tween_Alpha(0);
        mReflow.SubmitTweenBlock();
        mTweening = true;
    }
}
