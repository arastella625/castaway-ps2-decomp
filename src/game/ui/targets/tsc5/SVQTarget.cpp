#include "game/ui/targets/tsc5/SVQTarget.h"
#include "base/core/ewcs.h"
#include "common/EGlobal.h"
#include "game/AptViewer.h"
#include "game/UIDB.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIQDTarget.h"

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

// Selections 0 and 2 save first, to the memory card source 4 or 9 (UIDB's MEM_source);
// 1 asks to quit without saving, 3 shuts the screen and any other closes it.
void SVQTarget::OnSaveQuitDialogClose(int selection)
{
    if (selection == 0) {
        UIDB::UIDBSetInt("MEM_source", 4);
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x1F);
    } else if (selection == 1) {
        SpawnSaveQuitDialogBox(3);
        mDialogState = 0;
    } else if (selection == 2) {
        UIDB::UIDBSetInt("MEM_source", 9);
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x1F);
    } else if (selection == 3) {
        Shutdown();
    } else {
        UIObjectBase::AptViewer_CallFunction("O2T_GameSaveDone", 0, 0, 0, 0);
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

// Both functions below compile to the game's words, but each reads a member function pointer
// from .rodata, which rebuild.py links only for a function in rebuild/exceptions.txt. They stay
// parked until the owner decides on those lines.
#ifdef NON_MATCHING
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

void SVQTarget::GetWantToSaveString()
{
    mDialog.field_0x30 = _globals.GetPDAString("header_options_savequit");
    mDialog.field_0x2c = _globals.GetNewUIString("pause_save_quit_body", 0);
    mDialog.mNumButtons = 3;
    mDialog.field_0x34 = _globals.GetNewUIString("pause_save", 0);
    mDialog.field_0x38 = _globals.GetNewUIString("pause_quit", 0);
    mDialog.field_0x3c = _globals.GetNewUIString("pause_save_and_quit", 0);
    mDialog.mSelectionFunctor =
        makeFunctor((CBFunctor1<int> *)0, *this, &SVQTarget::OnSaveQuitDialogClose);
}
#endif
