#include "game/ui/targets/tsc5/SVQTarget.h"
#include "common/EGlobal.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/targets/s2c/H2DTarget.h"

// In a file of its own for the reason given in SVQTargetSaveDialog.cpp.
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
