#include "common/EGlobal.h"
#include "game/CameraDirector.h"
#include "game/simulator/core/EdithDialogPrimitive.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/statemachine/StateMachineFlow.h"

// Wii: ObjectModule::IsFamilyMemberAwakeAndVisible (0x2550D8), inlined here.
static inline bool FamilyMemberAwakeAndVisible(ObjectModule *module)
{
    for (cXPerson **it = module->mPeople.begin(); it != module->mPeople.end(); ++it) {
        if (!(*it)->IsSleeping() && ((cXObject *)*it)->IsInWorld() && !(*it)->IsPet() &&
            (*it)->IsSelectableByPlayer())
            return true;
    }
    return false;
}

// Shows the dialog of the tree's Dialog primitive. The next call finds the player's answer in
// overrideDialogReturnCode. Returns 4 while a dialog that needs an answer is up.
long cXObject::TryDialog(StackElem *elem, XPrimParam *param, bool modal)
{
    EGlobal *globals = Globs::pEORGlobals;
    if (param == 0)
        return 0;
    DialogParam dialog = *(DialogParam *)param;
    RewriteDialogParamIndices(dialog);
    if (overrideDialogReturnCode != 4) {
        long code = overrideDialogReturnCode;
        int result = _globals.mEdithDialog->GetModalDialogResult();
        mTemps[dialog.GetResultTemp()] = result;
        overrideDialogReturnCode = 4;
        return code;
    }
    if (StateMachineFlow::IsFlowRequestPending())
        return 1;
    bool letterBox = false;
    if (_globals.mCameraDirector && _globals.mCameraDirector->IsInControl() &&
        _globals.mCameraDirector->GetLetterBox())
        letterBox = true;
    bool nobody = !FamilyMemberAwakeAndVisible(GetObjectModule());
    bool question = (dialog.field_0x5 & 0xf) == 4;
    if ((dialog.field_0x5 & 0xf) == 0 && (dialog.mButton2 != 0xfe || dialog.mButton1 != 0xfe))
        question = true;
    if (question) {
        if (letterBox || nobody) {
            SetTemp(0, 0);
            return 1;
        }
    } else if ((dialog.field_0x5 & 0xf) == 1 || (dialog.field_0x5 & 0xf) == 2) {
        if (nobody)
            return 1;
    } else if ((dialog.field_0x5 & 0xf) == 5) {
        if (nobody)
            return 1;
    } else if (letterBox || nobody) {
        return 1;
    }
    if ((dialog.field_0x5 & 0xf) >= 6) {
        _globals.mEdithDialog->SetDialog(elem, (DialogParam *)param, this, false);
        return 1;
    }
    if (globals->mDisableEdithDialogs)
        return 1;
    if (!_globals.mEdithDialog->SetDialog(elem, &dialog, this, modal))
        return 1;
    if ((dialog.field_0x5 & 0xf) == 0 || (dialog.field_0x5 & 0xf) == 3 || (dialog.field_0x5 & 0xf) == 4)
        return 4;
    return 1;
}
