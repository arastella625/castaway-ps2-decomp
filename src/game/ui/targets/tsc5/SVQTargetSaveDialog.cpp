#include "game/ui/targets/tsc5/SVQTarget.h"
#include "common/EGlobal.h"
#include "game/UIDB.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/statemachine/UIObjectBase.h"

// In a file of their own: rebuild/test_exceptions.py takes every member pointer in an object for the
// listed function's own, so two listed functions with different pointers can't share one. The
// callback has to stay beside its user, or the rebuild doesn't see the pointer as one.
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
