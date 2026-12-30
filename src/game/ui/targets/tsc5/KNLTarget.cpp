#include "game/ui/targets/tsc5/KNLTarget.h"
#include "base/core/ewcs.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "common/EGlobal.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/UIDB.h"
#include "game/simulator/utility/StringBuffer2.h"
#include "game/simulator/core/cXObject.h"
#include "game/statemachine/StateMachineFlow.h"

// As in UIObjectBase.cpp: Wii's MoneyStringType and GetMoneyString (game/unity). Names ours.
enum MoneyStringType { MONEY_STRING_0 = 0, MONEY_STRING_1 = 1, MONEY_STRING_2 = 2 };
void GetMoneyString(int amount, StackString2<256> &out, MoneyStringType type); // 0x33EE38

// The game's copy is TutorialGUIManager's (0x4CFCB8); see TIRTarget.cpp.
static const char sLoaded[] = "loaded";

int KNLTarget::PetPointsToSpend()
{
    return mDays * m_sCostPerKennelDay;
}

// The movie's layout numbers, the same as PPCTarget's.
int KNLTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x20);
    value[0] = 0;
    if (strcmp("KNL_exists", name) == 0)
        strcpy(value, sLoaded);
    else if (UIObjectBase::varcmp("KNL_swf_Type", name))
        Sprintf(value, "%i", 2);
    else if (UIObjectBase::varcmp("KNL_swf_boxWidth", name))
        Sprintf(value, "%i", 0x1c0);
    else if (UIObjectBase::varcmp("KNL_swf_boxHeight1", name))
        Sprintf(value, "%i", 0x180);
    else if (UIObjectBase::varcmp("KNL_swf_boxHeight2", name))
        Sprintf(value, "%i", 0x28);
    else if (UIObjectBase::varcmp("KNL_swf_boxHeight3", name))
        Sprintf(value, "%i", 0x80);
    strlen(value);
    return (int)value;
}

// PPCTarget::Update's logic, with an else between the show and the hide.
void KNLTarget::Update()
{
    if (!field_0xac && field_0xa0) {
        if (field_0xa8 && !field_0xa4)
            ShowKNLMenu_Begin();
        else if (!field_0xa8 && field_0xa4)
            HideKNLMenu_Begin();
    }
    mSpinner.Update(mFilter);
    if (!field_0xc0 && !mSpinner.GetFramesPressed())
        UpdateSwfArrowState((KNLArrowState)1, (KNLArrowState)1, true);
}

// The same as PPCTarget's pair.
void KNLTarget::ShowKNLMenu_Begin()
{
    UIAUDIO::Instance()->PlaySound(0xAE80F928);
    mFilter = UIObjectBase::pushAptButtonFilterALL("KNLTarget");
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("KNL");
    mReflow.Reflow_Visibility(true);
    mReflow.Reflow_Alpha(0);
    mReflow.SubmitReflowBlock();
    mReflow.OpenTweenBlock("KNL", 0xfa, 0, "show_callback_KNL");
    mReflow.Tween_Alpha(0xff);
    mReflow.SubmitTweenBlock();
    field_0xac = true;
    field_0xa4 = true;
}

void KNLTarget::HideKNLMenu_Begin()
{
    if (mFilter != 0) {
        UIObjectBase::popAptButtonFilter(mFilter);
        mFilter = 0;
    }
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("KNL");
    mReflow.Reflow_Alpha(0xff);
    mReflow.SubmitReflowBlock();
    mReflow.OpenTweenBlock("KNL", 0xfa, 0, "hide_callback_KNL");
    mReflow.Tween_Alpha(0);
    mReflow.SubmitTweenBlock();
    field_0xac = true;
    field_0xa4 = false;
}

// Sets the minus and plus arrows' animations: 0 off, 1 up, 2 down. With submit false the
// caller has a reflow block open already.
void KNLTarget::UpdateSwfArrowState(KNLArrowState left, KNLArrowState right, bool submit)
{
    if (submit)
        mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("KNL_Minus");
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
    mReflow.Reflow_Id("KNL_Plus");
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

KNLTarget::KNLTarget()
    : field_0xa0(false), field_0xa4(false), field_0xa8(false), field_0xac(false), mFilter(0), mDays(0)
{
    UI_OBJECT_FUNCTORS(KNLTarget);
    mBankName = "KNLTarget";
    UIObjectBaseInit();
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    InstallGetVariableCommand("KNL_exists");
    InstallGetVariableCommand("KNL_swf_boxWidth");
    InstallGetVariableCommand("KNL_swf_Type");
    InstallGetVariableCommand("KNL_swf_boxHeight1");
    InstallGetVariableCommand("KNL_swf_boxHeight2");
    InstallGetVariableCommand("KNL_swf_boxHeight3");
    InstallSetVariableCommand("KNL_ready");
    InstallSetVariableCommand("KNL_loaded");
    InstallSetVariableCommand("show_callback_KNL");
    InstallSetVariableCommand("hide_callback_KNL");
    InstallSetVariableCommand("KNL_DPAD_UP");
    InstallSetVariableCommand("KNL_DPAD_DOWN");
    InstallSetVariableCommand("KNL_DPAD_RIGHT");
    InstallSetVariableCommand("KNL_DPAD_LEFT");
    InstallSetVariableCommand("KNL_X");
    InstallSetVariableCommand("KNL_CANCEL");
    InstallGetLocalizableCommand("KNL_DitchDays");
    InstallGetLocalizableCommand("KNL_Simoleons");
    Install2DObject("KNL_Icon", 0x79859496, 0);
    Install2DObject("KNL_SimoleonsIcon", 0xACEA2418, 0);
    Install2DObject("KNL_DitchDaysIcon", 0xB33757B8, 0);
    InstallAudio("KNL_SELECT_SOUND", 0x374BDCEA);
    InstallAudio("KNL_DOWN_SOUND", 0xCD34ABDC);
    InstallAudio("KNL_UP_SOUND", 0x0064AC15);
    InstallAudio("KNL_ERROR_SOUND", 0x3804219F);
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x46);
    ShowKNLMenu();
    UpdateSelectionState(0);
    m_sUserEnteredDays = 0;
    CURTarget::Instance()->DelVisibilityRef(mCursorRef, "Pet Kennel Init (KNLTarget::KNLTarget)");
}

// Both numbers as money strings.
// Unloads the screen (0x46), lets go of the base's tables, and gives back its cursor reference.
KNLTarget::~KNLTarget()
{
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x46);
    UIObjectBaseClean();
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "Pet Kennel Exit (KNLTarget::~KNLTarget)");
}

int KNLTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (UIObjectBase::varcmp("KNL_Simoleons", name))
        UIObjectBase::makeMoneyString(PetPointsToSpend(), text, false);
    else if (UIObjectBase::varcmp("KNL_DitchDays", name))
        UIObjectBase::makeMoneyString(mDays, text, false);
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}

// Wii: OnDpadLeft and OnDpadRight, the days stepped by the spinner's speed (half the frames
// held, plus one). Left returns 1 and Right 0 on the Wii as well.
bool KNLTarget::OnDpadLeft()
{
    if (!field_0xa4)
        return false;
    if (!field_0xc0) {
        UpdateSwfArrowState((KNLArrowState)2, (KNLArrowState)1, true);
        mDays -= mSpinner.GetFramesPressed() / 2 + 1;
        if (mDays < 0)
            mDays = 0;
        mSpinner.NotifyInputHappened();
        CapDitchAmount();
        RefreshLocalizables();
    }
    return true;
}

bool KNLTarget::OnDpadRight()
{
    if (!field_0xa4)
        return false;
    if (!field_0xc0) {
        UpdateSwfArrowState((KNLArrowState)1, (KNLArrowState)2, true);
        mDays += mSpinner.GetFramesPressed() / 2 + 1;
        mSpinner.NotifyInputHappened();
        CapDitchAmount();
        RefreshLocalizables();
    }
    return false;
}

// Wii: RefreshLocalizables, the pet-point balance into the UI database and the two reflowed
// lines resized.
void KNLTarget::RefreshLocalizables()
{
    StackString2<256> text;
    GetMoneyString(GetSimPetPoints(), text, MONEY_STRING_1);
    UIDB::UIDBSetString("simoleons", text.c_str());
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("KNL_Simoleons");
    mReflow.Reflow_FontSizeOverride(12);
    mReflow.Reflow_Id("KNL_DitchDaysResultText");
    mReflow.Reflow_FontSizeOverride(12);
    mReflow.SubmitReflowBlock();
}

// Wii's body. hide_callback_KNL's two inlines are the Wii's SetOverrideDialogReturnCode and
// SetFlowRequest.
void KNLTarget::SetVariable(const char *name, const char *value)
{
    if (strcmp("KNL_ready", name) == 0) {
        UpdateSwfArrowState((KNLArrowState)1, (KNLArrowState)1, true);
    } else if (strcmp("KNL_loaded", name) == 0) {
        field_0xa0 = true;
    } else if (strcmp("show_callback_KNL", name) == 0) {
        field_0xac = false;
    } else if (strcmp("hide_callback_KNL", name) == 0) {
        field_0xac = false;
        mReflow.ResetVisibility("KNL", false);
        if (m_sUserEnteredDays > 0)
            cXObject::overrideDialogReturnCode = 1;
        else
            cXObject::overrideDialogReturnCode = 0;
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)10);
    } else if (strcmp(name, "KNL_DPAD_UP") == 0) {
        OnDpadUp();
    } else if (strcmp(name, "KNL_DPAD_DOWN") == 0) {
        OnDpadDown();
    } else if (strcmp(name, "KNL_DPAD_LEFT") == 0) {
        OnDpadLeft();
    } else if (strcmp(name, "KNL_DPAD_RIGHT") == 0) {
        OnDpadRight();
    } else if (strcmp(name, "KNL_X") == 0) {
        OnSelect();
    } else if (strcmp(name, "KNL_CANCEL") == 0) {
        UIAUDIO::Instance()->PlaySound(0x2AAFF358);
        HideKNLMenu();
    }
}

bool KNLTarget::OnDpadUp()
{
    if (!field_0xa4)
        return false;
    if (field_0xc0 > 0)
        UpdateSelectionState(field_0xc0 - 1);
    return true;
}

bool KNLTarget::OnDpadDown()
{
    if (!field_0xa4)
        return false;
    if (field_0xc0 < 2)
        UpdateSelectionState(field_0xc0 + 1);
    return true;
}

void KNLTarget::HideKNLMenu()
{
    field_0xa8 = false;
}

// Keeps the days between nothing and the fewest of what the Sim's pet points buy and the limit.
void KNLTarget::CapDitchAmount()
{
    if (mDays < 0) {
        UIAUDIO::Instance()->PlaySound(0x3804219F);
        mDays = 0;
    } else if (mDays * m_sCostPerKennelDay > GetSimPetPoints()) {
        UIAUDIO::Instance()->PlaySound(0x3804219F);
        mDays = GetSimPetPoints() / m_sCostPerKennelDay;
    } else if (mDays > m_sMaximumKennelDays) {
        UIAUDIO::Instance()->PlaySound(0x3804219F);
        mDays = m_sMaximumKennelDays;
    } else {
        UIAUDIO::Instance()->PlaySound(0x64AC15);
    }
}

bool KNLTarget::OnSelect()
{
    if (!field_0xa4)
        return false;
    switch (field_0xc0) {
    case 0:
        break;
    case 1:
        if (mDays == 0) {
            UIAUDIO::Instance()->PlaySound(0x3804219F);
        } else {
            UIAUDIO::Instance()->PlaySound(0xCF99DB1E);
            HideKNLMenu();
        }
        break;
    case 2:
        UIAUDIO::Instance()->PlaySound(0x2AAFF358);
        HideKNLMenu();
        break;
    }
    return true;
}

void KNLTarget::UpdateSelectionState(int selection)
{
    UIAUDIO::Instance()->PlaySound(0x64AC15);
    field_0xc0 = selection;
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("KNL_SimoleonsSelection");
    mReflow.Reflow_Visibility(field_0xc0 == 0);
    mReflow.Reflow_Id("KNL_button_OK");
    mReflow.Reflow_Action(field_0xc0 == 1 ? "Select" : "Unselect");
    mReflow.Reflow_Id("KNL_button_Cancel");
    mReflow.Reflow_Action(field_0xc0 == 2 ? "Select" : "Unselect");
    if (field_0xc0 == 0)
        UpdateSwfArrowState((KNLArrowState)1, (KNLArrowState)1, false);
    else
        UpdateSwfArrowState((KNLArrowState)0, (KNLArrowState)0, false);
    mReflow.SubmitReflowBlock();
}

void KNLTarget::ShowKNLMenu()
{
    field_0xa8 = true;
}

int KNLTarget::GetCostPerDay()
{
    return m_sCostPerKennelDay;
}
