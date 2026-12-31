#include "game/ui/targets/tsc5/SVQTarget.h"
#include "common/EGlobal.h"
#include "game/statemachine/StateMachineFlow.h"

// In a file of its own for the reason given in SVQTargetSaveDialog.cpp.
void SVQTarget::OnQuitConfirmDialogClose(int selection)
{
    if (selection == 1) {
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)1);
    } else {
        SpawnSaveQuitDialogBox(mDialogState);
        mDialogState = 4;
    }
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
