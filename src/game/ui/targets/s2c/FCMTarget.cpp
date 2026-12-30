#include "game/ui/targets/s2c/FCMTarget.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/ui/core/UIQDTarget.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIScreenManager.h"

// Wii: ewcslen__FPCUs (base/core).

FCMTarget::FCMTarget()
    : mLoaded(false), mShown(false), mTweening(false), mWantShown(false), mZenith(false), mTargetLevel(0),
      mLevel(0)
{
    UI_OBJECT_FUNCTORS(FCMTarget);
    mBankName = "FCMTarget";
    UIObjectBaseInit();
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    InstallGetVariableCommand("FCM_exists");
    InstallSetVariableCommand("show_callback_FCM");
    InstallSetVariableCommand("hide_callback_FCM");
    InstallSetVariableCommand("tween_zenith_FCM");
    InstallSetVariableCommand("show_fire_tween_FCM");
    InstallSetVariableCommand("hide_fire_tween_FCM");
    Install2DObject("FCM_overlay", 0x9E6FFDFF, 0);
    Install2DObject("FCM_fullbar", 0x417577B4, 0);
    Install2DObject("FCM_cap", 0x99E804CB, 0);
    Install2DObject("FCM_bottom", 0x4B0A9D08, 0);
    Install2DObject("FCM_fire", 0x081FC6AF, 0);
    mFireTween = false;
    mFireTween2 = false;
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x3F);
}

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

// Update fades the meter out once this is clear (BBHTarget::Update calls it as the HUD hides).
void FCMTarget::HideFireCodeMeter()
{
    mWantShown = false;
}

// Tweens the bar and its cap from the shown level to the target, six frames a level plus 33;
// "tween_zenith_FCM" clears mZenith at the end. The fire fades in above level 96, out below.
void FCMTarget::UpdateFireCodeMeter()
{
    if (!mShown)
        return;
    if (mWantShown)
        SetMeterHeight(GetFireCodeMeterLevel());
    int target = mTargetLevel;
    int current = mLevel;
    if (target != current && !mZenith) {
        u32 height = (u32)((float)target * 0.01f * 53.0f);
        int diff = current - target;
        if (diff < 0)
            diff = target - current;
        int duration = diff * 6 + 0x21;
        height += (height + 1) & 1;
        u32 half = height >> 1;
        int y = 0x68 - half;
        mReflow.OpenTweenBlock("FCM_fullbar", duration, 0, "tween_zenith_FCM");
        mReflow.Tween_H(height);
        mReflow.Tween_Y(y);
        mReflow.SubmitTweenBlock();
        mReflow.OpenTweenBlock("FCM_cap", duration, 0, "NO_CALLBACK");
        mReflow.Tween_Y(y - half - 11);
        mReflow.SubmitTweenBlock();
        mZenith = true;
        mLevel = mTargetLevel;
    }
    if (mLevel > 0x60) {
        if (!mFireTween2 && !mFireTween) {
            mReflow.OpenTweenBlock("FCM_fire", 250, 0, "show_fire_tween_FCM");
            mReflow.Tween_Alpha(0xff);
            mReflow.SubmitTweenBlock();
            mFireTween = true;
        }
    } else if (mFireTween2 && !mFireTween) {
        mReflow.OpenTweenBlock("FCM_fire", 250, 0, "hide_fire_tween_FCM");
        mReflow.Tween_Alpha(0);
        mReflow.SubmitTweenBlock();
        mFireTween = true;
    }
}

// The bar is 53 units at level 100, its height rounded up to even and centred on y 0x68; the
// cap sits on top and the fire shows above level 96. PS2 has no widescreen offset (Wii's X).
// Wii divides by 100; the game multiplies by 0.01f, so the source does too.
void FCMTarget::ShowFireCodeMeter()
{
    mLevel = GetFireCodeMeterLevel();
    u32 height = (u32)((float)mLevel * 0.01f * 53.0f);
    height += (height + 1) & 1;
    u32 half = height >> 1;
    int y = 0x68 - half;
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("FCM");
    mReflow.Reflow_Visibility(true);
    mReflow.Reflow_X(0);
    mReflow.Reflow_Id("FCM_fullbar");
    mReflow.Reflow_H(height);
    mReflow.Reflow_Y(y);
    mReflow.Reflow_Id("FCM_cap");
    mReflow.Reflow_Y(y - half - 11);
    mReflow.Reflow_Id("FCM_fire");
    if (mLevel > 0x60) {
        mReflow.Reflow_Alpha(0xff);
        mFireTween2 = true;
    } else {
        mReflow.Reflow_Alpha(0);
        mFireTween2 = false;
    }
    mReflow.SubmitReflowBlock();
    mWantShown = true;
}

void FCMTarget::SetMeterHeight(int level)
{
    if (level < 0) {
        mTargetLevel = 0;
        return;
    }
    if (level > 100) {
        mTargetLevel = 100;
        return;
    }
    mTargetLevel = level;
}

int FCMTarget::GetFireCodeMeterLevel()
{
    return (int)(UISimulatorSupport::FireMarshall::GetCompositeFireValue(false) * 100.0f);
}
