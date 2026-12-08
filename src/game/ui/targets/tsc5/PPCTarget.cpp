#include "game/ui/targets/tsc5/PPCTarget.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "base/core/ewcs.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/statemachine/UIObjectBase.h"
#include "common/EGlobal.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/simulator/core/cXObject.h"
#include "game/statemachine/StateMachineFlow.h"

// The game's copy is TutorialGUIManager's (0x4CFCB8); see TIRTarget.cpp.
static const char sLoaded[] = "loaded";

int PPCTarget::SimoleonsToConvert()
{
    return mPetPoints * UISimulatorSupport::GetSimoleonsPerPetPoint();
}

// The movie's layout numbers: the panel type and the box sizes.
int PPCTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x20);
    value[0] = 0;
    if (strcmp("PPC_exists", name) == 0)
        strcpy(value, sLoaded);
    else if (UIObjectBase::varcmp("PPC_swf_Type", name))
        Sprintf(value, "%i", 2);
    else if (UIObjectBase::varcmp("PPC_swf_boxWidth", name))
        Sprintf(value, "%i", 0x1c0);
    else if (UIObjectBase::varcmp("PPC_swf_boxHeight1", name))
        Sprintf(value, "%i", 0x180);
    else if (UIObjectBase::varcmp("PPC_swf_boxHeight2", name))
        Sprintf(value, "%i", 0x28);
    else if (UIObjectBase::varcmp("PPC_swf_boxHeight3", name))
        Sprintf(value, "%i", 0x80);
    strlen(value);
    return (int)value;
}

// Opens or closes the menu when the two flags disagree, then runs the spinner; with no input
// held, both arrows go back to their normal state.
void PPCTarget::Update()
{
    if (!field_0xac && field_0xa0) {
        if (field_0xa8 && !field_0xa4)
            ShowPPCMenu_Begin();
        if (!field_0xa8 && field_0xa4)
            HidePPCMenu_Begin();
    }
    mSpinner.Update(mFilter);
    if (!field_0xbc && !mSpinner.GetFramesPressed())
        UpdateSwfArrowState((PPCArrowState)1, (PPCArrowState)1, true);
}

// Fades the menu in over 250 ms and takes the buttons while it is open.
void PPCTarget::ShowPPCMenu_Begin()
{
    UIAUDIO::Instance()->PlaySound(0xAE80F928);
    mFilter = UIObjectBase::pushAptButtonFilterALL("PPCTarget");
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("PPC");
    mReflow.Reflow_Visibility(true);
    mReflow.Reflow_Alpha(0);
    mReflow.SubmitReflowBlock();
    mReflow.OpenTweenBlock("PPC", 0xfa, 0, "show_callback_PPC");
    mReflow.Tween_Alpha(0xff);
    mReflow.SubmitTweenBlock();
    field_0xac = true;
    field_0xa4 = true;
}

void PPCTarget::HidePPCMenu_Begin()
{
    if (mFilter != 0) {
        UIObjectBase::popAptButtonFilter(mFilter);
        mFilter = 0;
    }
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("PPC");
    mReflow.Reflow_Alpha(0xff);
    mReflow.SubmitReflowBlock();
    mReflow.OpenTweenBlock("PPC", 0xfa, 0, "hide_callback_PPC");
    mReflow.Tween_Alpha(0);
    mReflow.SubmitTweenBlock();
    field_0xac = true;
    field_0xa4 = false;
}

// Sets the minus and plus arrows' animations: 0 off, 1 up, 2 down. With submit false the
// caller has a reflow block open already.
void PPCTarget::UpdateSwfArrowState(PPCArrowState left, PPCArrowState right, bool submit)
{
    if (submit)
        mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("PPC_Minus");
    switch (left) {
    case 0:
        mReflow.Reflow_SwfAnimation("off");
        break;
    case 1:
        mReflow.Reflow_SwfAnimation("up");
        break;
    case 2:
        mReflow.Reflow_SwfAnimation("down");
        break;
    }
    mReflow.Reflow_Id("PPC_Plus");
    switch (right) {
    case 0:
        mReflow.Reflow_SwfAnimation("off");
        break;
    case 1:
        mReflow.Reflow_SwfAnimation("up");
        break;
    case 2:
        mReflow.Reflow_SwfAnimation("down");
        break;
    }
    if (submit)
        mReflow.SubmitReflowBlock();
}

// Unloads the screen (0x45), lets go of the base's tables, and gives back its cursor reference.
PPCTarget::~PPCTarget()
{
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x45);
    UIObjectBaseClean();
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "ATM Exit (PPCTarget::~PPCTarget)");
}

// Both numbers as money strings.
int PPCTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (UIObjectBase::varcmp("PPC_Simoleons", name))
        UIObjectBase::makeMoneyString(SimoleonsToConvert(), text, false);
    else if (UIObjectBase::varcmp("PPC_Petpoints", name))
        UIObjectBase::makeMoneyString(mPetPoints, text, false);
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}

// The movie's callbacks compare the name first; the buttons compare it second. The hide
// callback returns the dialog code 0 and asks for game state 10.
void PPCTarget::SetVariable(const char *name, const char *value)
{
    if (UIObjectBase::varcmp("PPC_ready", name)) {
        UpdateSwfArrowState((PPCArrowState)1, (PPCArrowState)1, true);
    } else if (UIObjectBase::varcmp("PPC_loaded", name)) {
        field_0xa0 = true;
    } else if (UIObjectBase::varcmp("show_callback_PPC", name)) {
        field_0xac = false;
        mMenuShown = true;
    } else if (UIObjectBase::varcmp("hide_callback_PPC", name)) {
        field_0xac = false;
        mReflow.ResetVisibility("PPC", false);
        cXObject::overrideDialogReturnCode = 0;
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)10);
    } else if (UIObjectBase::varcmp(name, "PPC_DPAD_UP")) {
        OnDpadUp();
    } else if (UIObjectBase::varcmp(name, "PPC_DPAD_DOWN")) {
        OnDpadDown();
    } else if (UIObjectBase::varcmp(name, "PPC_DPAD_LEFT")) {
        OnDpadLeft();
    } else if (UIObjectBase::varcmp(name, "PPC_DPAD_RIGHT")) {
        OnDpadRight();
    } else if (UIObjectBase::varcmp(name, "PPC_X")) {
        OnSelect();
    } else if (UIObjectBase::varcmp(name, "PPC_CANCEL")) {
        if (mMenuShown)
            HidePPCMenu();
    }
}