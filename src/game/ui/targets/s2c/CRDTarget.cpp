#include "game/ui/targets/s2c/CRDTarget.h"
#include "game/ui/core/UIReflow.h"

// The Wii's version first gives the cursor back (CURTarget); PS2 has no cursor here.
void CRDTarget::HideCredits()
{
    UIReflow reflow;
    if (mShown && !mTweening) {
        reflow.OpenTweenBlock("CRD", 250, 0, "CRD_hide_callback");
        reflow.Tween_Alpha(0);
        reflow.SubmitTweenBlock();
        mTweening = true;
    }
}

void CRDTarget::ShowPhoto()
{
    UIReflow reflow;
    reflow.OpenReflowBlock();
    reflow.Reflow_Id("CRD_photo");
    reflow.Reflow_Visibility(true);
    reflow.Reflow_X(640);
    reflow.SubmitReflowBlock();
    field_0x98 = 0;
}

void CRDTarget::HidePhoto() const
{
    UIReflow reflow;
    reflow.ResetVisibility("CRD_photo", false);
}
