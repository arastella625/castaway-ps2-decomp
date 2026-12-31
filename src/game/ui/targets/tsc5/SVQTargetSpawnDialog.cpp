#include "game/ui/targets/tsc5/SVQTarget.h"
#include "common/EGlobal.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

// In a file of its own for the reason given in SVQTargetSaveDialog.cpp.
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
