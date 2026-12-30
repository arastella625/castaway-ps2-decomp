#include "game/ui/targets/s2c/RMDTarget.h"
#include "game/AptParagraph.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/GameData.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIReflow.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/targets/s2c/H2DTargetInline.h"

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

// Indexed by the kind of reward: the panel's title, its button text, its sound and the model
// (three IDs for the 3D table). The first two names are the Wii's.
extern const char *RMD_Title_Strings[6];  // 0x4CF690
extern const char *RMD_Button_Strings[6]; // 0x4CF6E8
extern u32 sRewardSounds[6];          // 0x499920
struct RewardModel {
    u32 field_0x0;
    u32 field_0x4;
    u32 field_0x8;
};
extern RewardModel sRewardModels[]; // 0x499938

// The logic is complete; 442 of the 530 words line up. The game keeps type * 4 for the title and
// the button in one register and a copy for the sound, ours keeps the title's apart, and the
// saved registers after it differ. Tried: locals for the strings, pointers to the entries, a
// reference to _globals, mType for type, and a local for the sound.
#ifdef NON_MATCHING
RMDTarget::RMDTarget(int type, int b) : mLoaded(false), mTweenState(0)
{
    field_0x9c = b;
    mType = type;
    UI_OBJECT_FUNCTORS(RMDTarget);
    mBankName = "RMDTarget";
    UIObjectBaseInit();
    mFilter = 0;
    mFilter = pushAptButtonFilterALL("RMDTarget");
    removeCmdFromAptButtonFilter(mFilter, 7);
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    InstallGetVariableCommand("RMD_exists");
    InstallSetVariableCommand("RMD_SELECT_BUTTON");
    InstallSetVariableCommand("hide_tween_RMD");
    InstallSetVariableCommand("show_tween_RMD");
    InstallGetLocalizableCommand("RMD_btn_text");
    InstallGetLocalizableCommand("RMD_title");
    Install2DObject("RMD_bg", 0xAE12E3C2, 0);
    Install2DObject("RMD_title_A1", 0x4B7B0C9C, 0);
    Install2DObject("RMD_title_A2", 0xA912C11B, 0);
    Install2DObject("RMD_title_A3", 0x35457F32, 0);
    Install2DObject("RMD_btn_A1", 0x4B7B0C9C, 0);
    Install2DObject("RMD_btn_A2", 0xA912C11B, 0);
    Install2DObject("RMD_btn_A3", 0x35457F32, 0);
    mTitle = _globals.GetNewUIString(RMD_Title_Strings[type], 0);
    mButtonText = _globals.GetNewUIString(RMD_Button_Strings[type], 0);
    Install3DObject("RMD_model", sRewardModels[type].field_0x0, sRewardModels[type].field_0x4,
                    sRewardModels[type].field_0x8, 0);
    mTimer = 60.000004f;
    if (_globals.mEnableModalDialogTimeout)
        mTimer = 1.0f;
    mTimedOut = false;
    IncPauseInline(false);
    mPaused = true;
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x42);
    SetupWidgets();
    StartShowTween();
    UIAUDIO::Instance()->PlaySound(sRewardSounds[type]);
}
#endif

// Wii's name. Sizes the panel's two frames to their texts; the pieces are 90 degree turned
// halves, so the widths are kept even.
void RMDTarget::SetupWidgets()
{
    EVec2 size;
    UIReflow reflow;
    reflow.OpenReflowBlock();
    AptParagraph paragraph;
    EVec4 colour(1.0f, 1.0f, 1.0f, 1.0f);
    EVec2 origin(0.0f, 0.0f);
    EVec2 bounds(640.0f, 0.0f);
    paragraph.Build(origin, bounds, 14.0f, colour, AptParagraph::kAlignment0,
                    (u16 *)mTitle.c_str());
    size.x = paragraph.GetPrintWidth();
    int width = (int)(size.x - 22.0f);
    if (width < 160)
        width = 160;
    u32 height = width + width % 2 + 8;
    reflow.Reflow_Id("RMD_title_container");
    reflow.Reflow_X(320 - (height + 0x26) / 2);
    reflow.Reflow_Y(0x154);
    reflow.Reflow_Id("RMD_title_A2");
    reflow.Reflow_Rotation(0.0f);
    reflow.Reflow_X(height / 2 + 0x13);
    reflow.Reflow_H(height);
    reflow.Reflow_Rotation(270.0f);
    reflow.Reflow_Id("RMD_title_A3");
    reflow.Reflow_X(height + 0x1C);
    reflow.Reflow_Id("RMD_title");
    reflow.Reflow_W(height + 0x1E);

    origin = EVec2(0.0f, 0.0f);
    bounds = EVec2(640.0f, 0.0f);
    paragraph.Build(origin, bounds, 14.0f, colour, AptParagraph::kAlignment0,
                    (u16 *)mButtonText.c_str());
    size.x = paragraph.GetPrintWidth();
    width = (int)(size.x + 36.0f - 28.0f);
    if (width < 48)
        width = 48;
    u32 height2 = width + width % 2 + 8;
    reflow.Reflow_Id("RMD_btn_container");
    reflow.Reflow_X(320 - (height2 + 0x2C) / 2);
    reflow.Reflow_Y(0x17E);
    reflow.Reflow_Id("RMD_btn_A2");
    reflow.Reflow_Rotation(0.0f);
    reflow.Reflow_X(height2 / 2 + 0x16);
    reflow.Reflow_H(height2);
    reflow.Reflow_Rotation(270.0f);
    reflow.Reflow_Id("RMD_btn_A3");
    reflow.Reflow_X(height2 + 0x21);
    reflow.Reflow_Id("RMD_btn_text");
    reflow.Reflow_W(height2 - 8);
    reflow.SubmitReflowBlock();
}
