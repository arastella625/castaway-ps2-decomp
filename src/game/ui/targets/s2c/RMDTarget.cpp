#include "game/ui/targets/s2c/RMDTarget.h"
#include "game/ui/core/UIReflow.h"

void RMDTarget::StartShowTween()
{
    if (mTweenState == 0) {
        mTweenState = 1;
        UIReflow reflow;
        reflow.OpenReflowBlock();
        reflow.Reflow_Id("RMD");
        reflow.Reflow_Alpha(0);
        reflow.Reflow_Visibility(true);
        reflow.Reflow_Id("RMD_model");
        reflow.Reflow_Visibility(false);
        reflow.SubmitReflowBlock();
        reflow.OpenTweenBlock("RMD", 250, 0, "show_tween_RMD");
        reflow.Tween_Alpha(0xff);
        reflow.SubmitTweenBlock();
    }
}

void RMDTarget::StartHideTween()
{
    if (mTweenState == 2) {
        mTweenState = 3;
        UIReflow reflow;
        reflow.OpenReflowBlock();
        reflow.Reflow_Id("RMD_model");
        reflow.Reflow_Visibility(false);
        reflow.SubmitReflowBlock();
        reflow.OpenTweenBlock("RMD", 250, 0, "hide_tween_RMD");
        reflow.Tween_Alpha(0);
        reflow.SubmitTweenBlock();
    }
}
