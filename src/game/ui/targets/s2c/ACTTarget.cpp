#include "game/ui/targets/s2c/ACTTarget.h"
#include "game/ui/core/UI2D.h"
#include "game/ui/core/UIReflow.h"

// Moves the "AQU_SelectorIcon" frame to the action the cancel cursor is on and puts the two
// cancel pictures on it and on the one the cursor left.
void ACTTarget::UpdateCancelModeWidgets()
{
    if (mCancelRecord || mLastCancelRecord) {
        UIReflow reflow;
        if (mCancelRecord) {
            reflow.OpenReflowBlock();
            reflow.Reflow_Id("AQU_SelectorIcon");
            reflow.Reflow_Visibility(true);
            reflow.Reflow_X(mCancelRecord->mX - 18);
            reflow.Reflow_Y(mCancelRecord->mY - 46);
            reflow.SubmitReflowBlock();
            Install2DObject(mCancelRecord->mIconName, 0x3ABEFC5A, 0);
        }
        if (mLastCancelRecord)
            Install2DObject(mLastCancelRecord->mIconName, 0xDD35680E, 0);
    }
}
