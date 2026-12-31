#include "game/ui/targets/tsc5/SVQTarget.h"
#include "base/core/ewcs.h"
#include "common/EGlobal.h"
#include "game/AptViewer.h"
#include "game/UIDB.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

// An array, not a literal, so that strcpy is called (see TutorialGUIManager.cpp).
static const char sLoaded[] = "loaded";

void SVQTarget::SetVariable(const char *a, const char *b)
{
}

void SVQTarget::Update()
{
}


int SVQTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x20);
    value[0] = 0;
    if (UIObjectBase::varcmp("SVQ_exists", name)) {
        mExists = 1;
        strcpy(value, sLoaded);
    }
    strlen(value);
    return (int)value;
}

SVQTarget::SVQTarget(SVQMode mode) : mExists(0), mMode(mode), mDialogState(4), mFilter(0)
{
    UI_OBJECT_FUNCTORS(SVQTarget);
    mBankName = "SVQTarget";
    UIObjectBaseInit();
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    InstallGetVariableCommand("SVQ_exists");
    mFilter = pushAptButtonFilterALL("SVQTarget");
    SpawnDialogsBegin();
}

inline void SVQTarget::SpawnDialogsBegin()
{
    switch (mMode) {
    case 0:
    default:
        mDialogId = 0x36D8A044;
        SpawnSaveQuitDialogBox(0);
        break;
    case 1:
        mDialogId = 0x4C544D65;
        SpawnSaveQuitDialogBox(2);
        break;
    }
}

// Copies the first eight characters of the name and never uses them; the text is empty.
SVQTarget::~SVQTarget()
{
    if (mFilter != 0) {
        UIObjectBase::popAptButtonFilter(mFilter);
        mFilter = 0;
    }
    UIObjectBaseClean();
}

// Cancel on a dialog goes back to the one before it; on the confirmed quit it shuts the screen.
void SVQTarget::OnCancelDialog()
{
    if (mDialogState == 4) {
        Shutdown();
    } else {
        SpawnSaveQuitDialogBox(mDialogState);
        mDialogState = 4;
    }
}

void SVQTarget::OnPetPlazaQuitDialogClose(int selection)
{
    if (selection == 1) {
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)1);
        UIObjectBase::AptViewer_CallFunction("O2T_GameSaveDone", 0, 0, 0, 0);
    } else {
        Shutdown();
    }
}

void SVQTarget::OnNeighborhoodDialogClose(int selection)
{
    if (selection == 1) {
        H2DTarget::ReleasePause(true);
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x2A);
        UIObjectBase::AptViewer_CallFunction("O2T_GameSaveDone", 0, 0, 0, 0);
    } else {
        Shutdown();
    }
}

void SVQTarget::OnQuitConfirmDialogClose(int selection)
{
    if (selection == 1) {
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)1);
    } else {
        SpawnSaveQuitDialogBox(mDialogState);
        mDialogState = 4;
    }
}

void SVQTarget::OnDeathQuitConfirmDialogClose(int selection)
{
    if (selection == 1)
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)1);
    else
        Shutdown();
}

void SVQTarget::OnSaveGameComplete(bool success)
{
    UIObjectBase::AptViewer_CallFunction("O2T_GameSaveDone", 0, 0, 0, 0);
    SpawnDialogsBegin();
}

int SVQTarget::GetLocalizable(const char *name)
{
    char key[0x100];
    strncpy(key, name, 8);
    key[8] = 0;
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

void SVQTarget::Setup_MainMenuPetPlazaDialog()
{
    mDialog.field_0x30 = _globals.GetNewUIString("pause_quit", 0);
    mDialog.field_0x2c = _globals.GetMemCardString("xbox_yesno_nosavebeforequit_body");
    mDialog.mNumButtons = 2;
    mDialog.field_0x34 = _globals.GetNewUIString("no", 0);
    mDialog.field_0x38 = _globals.GetNewUIString("yes", 0);
    mDialog.mSelectionFunctor =
        makeFunctor((CBFunctor1<int> *)0, *this, &SVQTarget::OnPetPlazaQuitDialogClose);
}

#ifdef NON_MATCHING
// Every word of these four matches. Parked because each holds the constant of a pointer to a member
// function, which the rebuild accepts only by an exception.
void SVQTarget::Setup_NeighborhoodDialog()
{
    mDialog.field_0x30 = _globals.GetPDAString("header_neighborhood");
    mDialog.field_0x2c = _globals.GetNewUIString("pause_neighborhood_body", 0);
    mDialog.mNumButtons = 2;
    mDialog.field_0x34 = _globals.GetNewUIString("no", 0);
    mDialog.field_0x38 = _globals.GetNewUIString("yes", 0);
    mDialog.mSelectionFunctor =
        makeFunctor((CBFunctor1<int> *)0, *this, &SVQTarget::OnNeighborhoodDialogClose);
}

void SVQTarget::Setup_QuitConfirmDialog()
{
    mDialogState = 0;
    mDialog.field_0x30 = _globals.GetNewUIString("pause_quit", 0);
    mDialog.field_0x2c = _globals.GetNewUIString("pause_quit_body", 0);
    mDialog.mNumButtons = 2;
    mDialog.field_0x34 = _globals.GetNewUIString("no", 0);
    mDialog.field_0x38 = _globals.GetNewUIString("yes", 0);
    mDialog.mSelectionFunctor =
        makeFunctor((CBFunctor1<int> *)0, *this, &SVQTarget::OnQuitConfirmDialogClose);
}

void SVQTarget::Setup_DeathQuitConfirmDialog()
{
    mDialogState = 4;
    mDialog.field_0x30 = _globals.GetNewUIString("pause_quit", 0);
    mDialog.field_0x2c = _globals.GetNewUIString("pause_quit_body", 0);
    mDialog.mNumButtons = 2;
    mDialog.field_0x34 = _globals.GetNewUIString("no", 0);
    mDialog.field_0x38 = _globals.GetNewUIString("yes", 0);
    mDialog.mSelectionFunctor =
        makeFunctor((CBFunctor1<int> *)0, *this, &SVQTarget::OnDeathQuitConfirmDialogClose);
}

// Shows the dialog of a state. Without a Sim, or with one about to die, the first dialog does not
// offer to save.
void SVQTarget::SpawnSaveQuitDialogBox(int state)
{
    mDialog.field_0xc = 0;
    mDialog.field_0x14 = 0;
    mDialog.field_0x1c = 1;
    mDialog.field_0x30 = (const u16 *)"\0";
    mDialog.field_0x44 = mDialogId;
    mDialog.field_0x20 = 0;
    mDialog.mZeroInputFunctor = makeFunctor((CBFunctor0 *)0, *this, &SVQTarget::OnCancelDialog);
    mDialog.mClosedFunctor = makeFunctor((CBFunctor0 *)0, mDialog, &UIDialog::DialogClosedCallback);
    switch (state) {
    case 0:
    default:
        if (UISimulatorSupport::IsDeathImminentOrNoSim() || _globals.field_0x4c4)
            Setup_DeathQuitConfirmDialog();
        else
            GetWantToSaveString();
        break;
    case 1:
        Setup_MainMenuPetPlazaDialog();
        break;
    case 2:
        Setup_NeighborhoodDialog();
        break;
    case 3:
        Setup_QuitConfirmDialog();
        break;
    }
    mDialog.SpawnDialog();
    UIObjectBase::AptViewer_CallFunction("O2T_GameSaveStart", 0, 0, 0, 0);
}
#endif
