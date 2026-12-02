#include "game/ui/targets/tsc5/KNLTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIAUDIO.h"

// The game's copy is TutorialGUIManager's (0x4CFCB8); see TIRTarget.cpp.
static const char sLoaded[] = "loaded";

int KNLTarget::PetPointsToSpend()
{
    return mDays * m_sCostPerKennelDay;
}

// The movie's layout numbers, the same as PPCTarget's.
char *KNLTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x20);
    value[0] = 0;
    if (strcmp("KNL_exists", name) == 0)
        strcpy(value, sLoaded);
    else if (UIObjectBase::varcmp("KNL_swf_Type", name))
        Sprintf(value, "%i", 2);
    else if (UIObjectBase::varcmp("KNL_swf_boxWidth", name))
        Sprintf(value, "%i", 0x1c0);
    else if (UIObjectBase::varcmp("KNL_swf_boxHeight1", name))
        Sprintf(value, "%i", 0x180);
    else if (UIObjectBase::varcmp("KNL_swf_boxHeight2", name))
        Sprintf(value, "%i", 0x28);
    else if (UIObjectBase::varcmp("KNL_swf_boxHeight3", name))
        Sprintf(value, "%i", 0x80);
    strlen(value);
    return value;
}

// PPCTarget::Update's logic, with an else between the show and the hide.
void KNLTarget::Update()
{
    if (!field_0xac && field_0xa0) {
        if (field_0xa8 && !field_0xa4)
            ShowKNLMenu_Begin();
        else if (!field_0xa8 && field_0xa4)
            HideKNLMenu_Begin();
    }
    mSpinner.Update(mFilter);
    if (!field_0xc0 && !mSpinner.GetFramesPressed())
        UpdateSwfArrowState((KNLArrowState)1, (KNLArrowState)1, true);
}

// The same as PPCTarget's pair.
void KNLTarget::ShowKNLMenu_Begin()
{
    UIAUDIO::Instance()->PlaySound(0xAE80F928);
    mFilter = UIObjectBase::pushAptButtonFilterALL("KNLTarget");
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("KNL");
    mReflow.Reflow_Visibility(true);
    mReflow.Reflow_Alpha(0);
    mReflow.SubmitReflowBlock();
    mReflow.OpenTweenBlock("KNL", 0xfa, 0, "show_callback_KNL");
    mReflow.Tween_Alpha(0xff);
    mReflow.SubmitTweenBlock();
    field_0xac = true;
    field_0xa4 = true;
}

void KNLTarget::HideKNLMenu_Begin()
{
    if (mFilter != 0) {
        UIObjectBase::popAptButtonFilter(mFilter);
        mFilter = 0;
    }
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("KNL");
    mReflow.Reflow_Alpha(0xff);
    mReflow.SubmitReflowBlock();
    mReflow.OpenTweenBlock("KNL", 0xfa, 0, "hide_callback_KNL");
    mReflow.Tween_Alpha(0);
    mReflow.SubmitTweenBlock();
    field_0xac = true;
    field_0xa4 = false;
}
