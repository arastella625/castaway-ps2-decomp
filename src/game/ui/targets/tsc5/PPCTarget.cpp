#include "game/ui/targets/tsc5/PPCTarget.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIAUDIO.h"

// The game's copy is TutorialGUIManager's (0x4CFCB8); see TIRTarget.cpp.
static const char sLoaded[] = "loaded";

int PPCTarget::SimoleonsToConvert()
{
    return mPetPoints * UISimulatorSupport::GetSimoleonsPerPetPoint();
}

// The movie's layout numbers: the panel type and the box sizes.
char *PPCTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x20);
    value[0] = 0;
    if (strcmp("PPC_exists", name) == 0)
        strcpy(value, sLoaded);
    else if (UIObjectBase::varcmp("PPC_swf_Type", name))
        Sprintf(value, "%i", 2);
    else if (UIObjectBase::varcmp("PPC_swf_boxWidth", name))
        Sprintf(value, "%i", 0x1c0);
    else if (UIObjectBase::varcmp("PPC_swf_boxHeight1", name))
        Sprintf(value, "%i", 0x180);
    else if (UIObjectBase::varcmp("PPC_swf_boxHeight2", name))
        Sprintf(value, "%i", 0x28);
    else if (UIObjectBase::varcmp("PPC_swf_boxHeight3", name))
        Sprintf(value, "%i", 0x80);
    strlen(value);
    return value;
}

// Opens or closes the menu when the two flags disagree, then runs the spinner; with no input
// held, both arrows go back to their normal state.
void PPCTarget::Update()
{
    if (!field_0xac && field_0xa0) {
        if (field_0xa8 && !field_0xa4)
            ShowPPCMenu_Begin();
        if (!field_0xa8 && field_0xa4)
            HidePPCMenu_Begin();
    }
    mSpinner.Update(mFilter);
    if (!field_0xbc && !mSpinner.GetFramesPressed())
        UpdateSwfArrowState((PPCArrowState)1, (PPCArrowState)1, true);
}

// Fades the menu in over 250 ms and takes the buttons while it is open.
void PPCTarget::ShowPPCMenu_Begin()
{
    UIAUDIO::Instance()->PlaySound(0xAE80F928);
    mFilter = UIObjectBase::pushAptButtonFilterALL("PPCTarget");
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("PPC");
    mReflow.Reflow_Visibility(true);
    mReflow.Reflow_Alpha(0);
    mReflow.SubmitReflowBlock();
    mReflow.OpenTweenBlock("PPC", 0xfa, 0, "show_callback_PPC");
    mReflow.Tween_Alpha(0xff);
    mReflow.SubmitTweenBlock();
    field_0xac = true;
    field_0xa4 = true;
}

void PPCTarget::HidePPCMenu_Begin()
{
    if (mFilter != 0) {
        UIObjectBase::popAptButtonFilter(mFilter);
        mFilter = 0;
    }
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("PPC");
    mReflow.Reflow_Alpha(0xff);
    mReflow.SubmitReflowBlock();
    mReflow.OpenTweenBlock("PPC", 0xfa, 0, "hide_callback_PPC");
    mReflow.Tween_Alpha(0);
    mReflow.SubmitTweenBlock();
    field_0xac = true;
    field_0xa4 = false;
}
