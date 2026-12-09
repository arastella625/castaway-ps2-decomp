#include "game/ui/targets/s2c/RMDTarget.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/GameData.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIReflow.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/targets/s2c/H2DTarget.h"

void RMDTarget::StartShowTween()
{
    if (mTweenState == 0) {
        mTweenState = 1;
        UIReflow reflow;
        reflow.OpenReflowBlock();
        reflow.Reflow_Id("RMD");
        reflow.Reflow_Alpha(0);
        reflow.Reflow_Visibility(true);
        reflow.Reflow_Id("RMD_model");
        reflow.Reflow_Visibility(false);
        reflow.SubmitReflowBlock();
        reflow.OpenTweenBlock("RMD", 250, 0, "show_tween_RMD");
        reflow.Tween_Alpha(0xff);
        reflow.SubmitTweenBlock();
    }
}

void RMDTarget::StartHideTween()
{
    if (mTweenState == 2) {
        mTweenState = 3;
        UIReflow reflow;
        reflow.OpenReflowBlock();
        reflow.Reflow_Id("RMD_model");
        reflow.Reflow_Visibility(false);
        reflow.SubmitReflowBlock();
        reflow.OpenTweenBlock("RMD", 250, 0, "hide_tween_RMD");
        reflow.Tween_Alpha(0);
        reflow.SubmitTweenBlock();
    }
}

// A string array, not a literal: strcpy from a literal is expanded inline, and the game calls it.
static const char sLoaded[] = "loaded";

int RMDTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (strcmp("RMD_exists", name) == 0) {
        mLoaded = true;
        strcpy(result, sLoaded);
    }
    strlen(result);
    return (int)result;
}

int RMDTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (strcmp("RMD_title", name) == 0)
        ewcscpy(text, mTitle.c_str());
    else if (strcmp("RMD_btn_text", name) == 0)
        ewcscpy(text, mButtonText.c_str());
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}

// Once shown, the panel counts its timer down and hides itself when it runs out.
void RMDTarget::Update()
{
    if (!mLoaded || mTweenState != 2 || mTimedOut)
        return;
    if (mTimer > 0.0f) {
        mTimer -= _dt;
        if (mTimer <= 0.0f) {
            mTimedOut = true;
            StartHideTween();
        }
    }
}

// Flash's select button hides a shown panel; the tween callbacks finish showing and hiding.
void RMDTarget::SetVariable(const char *name, const char *value)
{
    if (strcmp("RMD_SELECT_BUTTON", name) == 0) {
        if (mTweenState == 2)
            StartHideTween();
    } else if (strcmp("show_tween_RMD", name) == 0) {
        mTweenState = 2;
        UIReflow reflow;
        reflow.OpenReflowBlock();
        reflow.Reflow_Id("RMD_model");
        reflow.Reflow_Visibility(true);
        reflow.Reflow_Id("RMD_btn_container");
        reflow.Reflow_Visibility(true);
        reflow.Reflow_Id("RMD_title_container");
        reflow.Reflow_Visibility(true);
        reflow.SubmitReflowBlock();
    } else if (strcmp("hide_tween_RMD", name) == 0) {
        UIReflow reflow;
        reflow.ResetVisibility("RMD", false);
        UnloadDialog();
    }
}

// Wii's order: UnloadDialog's three releases without the tween state or the HUD callback,
// and the model's 3D entry goes before the screen.
RMDTarget::~RMDTarget()
{
    if (mFilter) {
        popAptButtonFilter(mFilter);
        mFilter = 0;
    }
    if (mPaused) {
        H2DTarget::ReleasePause(false);
        mPaused = false;
    }
    if (mLoaded) {
        UnInstall3DObject("RMD_model");
        _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x42);
        mLoaded = false;
    }
    UIObjectBaseClean();
}

// Closes the reward moment panel: its button filter, the HUD's pause and screen 0x42.
void RMDTarget::UnloadDialog()
{
    mTweenState = 4;
    if (mFilter) {
        popAptButtonFilter(mFilter);
        mFilter = 0;
    }
    if (mPaused) {
        H2DTarget::ReleasePause(false);
        mPaused = false;
    }
    if (mLoaded) {
        UIObjectBaseClean();
        _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x42);
        mLoaded = false;
        if (_gd.mHud)
            _gd.mHud->RewardMomentDialogClosed();
    }
}
