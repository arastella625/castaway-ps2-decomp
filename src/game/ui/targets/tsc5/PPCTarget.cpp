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
#include "game/UIDB.h"
#include "game/simulator/utility/StringBuffer2.h"

// As in UIObjectBase.cpp: Wii's MoneyStringType and GetMoneyString (game/unity). Names ours.
enum MoneyStringType { MONEY_STRING_0 = 0, MONEY_STRING_1 = 1, MONEY_STRING_2 = 2 };
void GetMoneyString(int amount, StackString2<256> &out, MoneyStringType type); // 0x33EE38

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

PPCTarget::PPCTarget()
    : field_0xa0(false), field_0xa4(false), field_0xa8(false), field_0xac(false), mMenuShown(false),
      mFilter(0), mPetPoints(0)
{
    UI_OBJECT_FUNCTORS(PPCTarget);
    mBankName = "PPCTarget";
    UIObjectBaseInit();
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    InstallGetVariableCommand("PPC_exists");
    InstallGetVariableCommand("PPC_swf_boxWidth");
    InstallGetVariableCommand("PPC_swf_Type");
    InstallGetVariableCommand("PPC_swf_boxHeight1");
    InstallGetVariableCommand("PPC_swf_boxHeight2");
    InstallGetVariableCommand("PPC_swf_boxHeight3");
    InstallSetVariableCommand("PPC_ready");
    InstallSetVariableCommand("PPC_loaded");
    InstallSetVariableCommand("show_callback_PPC");
    InstallSetVariableCommand("hide_callback_PPC");
    InstallSetVariableCommand("PPC_DPAD_UP");
    InstallSetVariableCommand("PPC_DPAD_DOWN");
    InstallSetVariableCommand("PPC_DPAD_RIGHT");
    InstallSetVariableCommand("PPC_DPAD_LEFT");
    InstallSetVariableCommand("PPC_X");
    InstallSetVariableCommand("PPC_CANCEL");
    InstallGetLocalizableCommand("PPC_Simoleons");
    InstallGetLocalizableCommand("PPC_Petpoints");
    Install2DObject("PPC_Taxi", 0x574E9CEA, 0);
    Install2DObject("PPC_SimoleonsIcon", 0xB21AA7AC, 0);
    Install2DObject("PPC_PetPointsIcon", 0xACEA2418, 0);
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x45);
    ShowPPCMenu();
    UpdateSelectionState(0);
    StackString2<256> money;
    GetMoneyString(GetSimulatorFunds(), money, MONEY_STRING_1);
    UIDB::UIDBSetString("simoleons", money.c_str());
    CURTarget::Instance()->DelVisibilityRef(mCursorRef, "ATM Init (PPCTarget::PPCTarget)");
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

// Wii: OnDpadUp to OnDpadRight. Up and down move the selection among three rows; left and
// right step the pet points while the first row is selected.
bool PPCTarget::OnDpadUp()
{
    if (!field_0xa4)
        return false;
    if (field_0xbc > 0)
        UpdateSelectionState(field_0xbc - 1);
    return true;
}

bool PPCTarget::OnDpadDown()
{
    if (!field_0xa4)
        return false;
    if (field_0xbc < 2)
        UpdateSelectionState(field_0xbc + 1);
    return true;
}

bool PPCTarget::OnDpadLeft()
{
    if (!field_0xa4)
        return false;
    if (!field_0xbc) {
        UpdateSwfArrowState((PPCArrowState)2, (PPCArrowState)1, true);
        mPetPoints -= mSpinner.GetFramesPressed() / 2 + 1;
        mSpinner.NotifyInputHappened();
        CapConversionAmount();
        RefreshLocalizables();
    }
    return true;
}

// Right speeds up with the square of the frames held, where left steps linearly.
bool PPCTarget::OnDpadRight()
{
    if (!field_0xa4)
        return false;
    if (!field_0xbc) {
        UpdateSwfArrowState((PPCArrowState)1, (PPCArrowState)2, true);
        int frames = mSpinner.GetFramesPressed();
        mPetPoints += (int)(0.5f * frames + 1.01f + frames * (0.1f * frames));
        mSpinner.NotifyInputHappened();
        CapConversionAmount();
        RefreshLocalizables();
    }
    return false;
}

// Wii: RefreshLocalizables, KNLTarget's with the Sim's funds and a third line. Inline under a
// second name as well: CommitTransaction inlines it.
inline void PPCTarget::RefreshLocalizablesInline()
{
    StackString2<256> text;
    GetMoneyString(GetSimulatorFunds(), text, MONEY_STRING_1);
    UIDB::UIDBSetString("simoleons", text.c_str());
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("PPC_Simoleons");
    mReflow.Reflow_FontSizeOverride(12);
    mReflow.Reflow_Id("PPC_PetpointsResultText");
    mReflow.Reflow_FontSizeOverride(12);
    mReflow.Reflow_Id("PPCPlayerMoney");
    mReflow.Reflow_FontSizeOverride(12);
    mReflow.SubmitReflowBlock();
}

// The body again rather than a call to the inline copy: through the call GCC makes the
// string's buffer address with addiu where the game has ori (1 word).
void PPCTarget::RefreshLocalizables()
{
    StackString2<256> text;
    GetMoneyString(GetSimulatorFunds(), text, MONEY_STRING_1);
    UIDB::UIDBSetString("simoleons", text.c_str());
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("PPC_Simoleons");
    mReflow.Reflow_FontSizeOverride(12);
    mReflow.Reflow_Id("PPC_PetpointsResultText");
    mReflow.Reflow_FontSizeOverride(12);
    mReflow.Reflow_Id("PPCPlayerMoney");
    mReflow.Reflow_FontSizeOverride(12);
    mReflow.SubmitReflowBlock();
}

// Wii: CommitTransaction, the pet points bought with the Sim's funds.
void PPCTarget::CommitTransaction()
{
    if (mPetPoints > 0) {
        UIDB::UIDBSetInt("DisableAnalogNavigation", 1);
        // SimoleonsToConvert and RefreshLocalizables inlined.
        SetSimulatorFunds(GetSimulatorFunds() - mPetPoints * UISimulatorSupport::GetSimoleonsPerPetPoint());
        CapConversionAmount();
        RefreshLocalizablesInline();
    }
}

void PPCTarget::HidePPCMenu()
{
    field_0xa8 = false;
}

// Keeps the amount between nothing and what the Sim's funds buy.
void PPCTarget::CapConversionAmount()
{
    if (SimoleonsToConvert() > GetSimulatorFunds()) {
        mPetPoints = GetSimulatorFunds() / UISimulatorSupport::GetSimoleonsPerPetPoint();
        UIAUDIO::Instance()->PlaySound(0x3804219F);
    } else if (mPetPoints < 0) {
        UIAUDIO::Instance()->PlaySound(0x3804219F);
        mPetPoints = 0;
    } else {
        UIAUDIO::Instance()->PlaySound(0x64AC15);
    }
}

// Row 1 is OK and row 2 is Cancel.
bool PPCTarget::OnSelect()
{
    if (!field_0xa4)
        return false;
    switch (field_0xbc) {
    case 0:
        break;
    case 1:
        UIAUDIO::Instance()->PlaySound(0xCF99DB1E);
        HidePPCMenu();
        CommitTransaction();
        break;
    case 2:
        mPetPoints = 0;
        UIAUDIO::Instance()->PlaySound(0x2AAFF358);
        HidePPCMenu();
        break;
    }
    return true;
}

void PPCTarget::UpdateSelectionState(int selection)
{
    UIAUDIO::Instance()->PlaySound(0x64AC15);
    field_0xbc = selection;
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("PPC_SimoleonsSelection");
    mReflow.Reflow_Visibility(field_0xbc == 0);
    mReflow.Reflow_Id("PPC_button_OK");
    mReflow.Reflow_Action(field_0xbc == 1 ? "Select" : "Unselect");
    mReflow.Reflow_Id("PPC_button_Cancel");
    mReflow.Reflow_Action(field_0xbc == 2 ? "Select" : "Unselect");
    if (field_0xbc == 0)
        UpdateSwfArrowState((PPCArrowState)1, (PPCArrowState)1, false);
    else
        UpdateSwfArrowState((PPCArrowState)0, (PPCArrowState)0, false);
    mReflow.SubmitReflowBlock();
}

void PPCTarget::ShowPPCMenu()
{
    field_0xa8 = true;
}
