#include "game/statemachine/TheSimsMaxisLogoState.h"
#include "game/ui/core/Wrapper.h"
#include "game/misc/WrapperPaneBase.h"
#include "common/EGlobal.h"

TheSimsMaxisLogoState::~TheSimsMaxisLogoState()
{
}

void TheSimsMaxisLogoState::Shutdown()
{
    mWrapper->WrapperShutdown();
    delete mWrapper;
    mWrapper = 0;
    mPane = 0;
}

// Wii: StateMachineState::Reset first. The brand line under the logo, then a one-second fade.
void TheSimsMaxisLogoState::Reset()
{
    mWrapper->WrapperReset();
    mPane->EnableDraw();
    mPane->SetTextItemText(0, _globals.GetNewUIString("maxis_logo_brand", 0));
    mPane->SetTextItemFontSize(0, 12.0f);
    mPane->SetTextItemStyle(0, 5);
    EVec2 pos(0.5f, 0.88f);
    mPane->SetTextItemPos(0, pos);
    mFader.FadeActivate();
    mFader.FadeIn(1.0f);
    mPane->SetAlpha(0.0f);
}

// Wii: StateMachineState::Update first. The pane follows the fade; once faded out, or at once
// with -skip_maxis_logo, state 6 is next. After six seconds the logo fades out.
void TheSimsMaxisLogoState::Update(float seconds)
{
    if (_globals.mSkipMaxisLogo) {
        OwnerSetNextState(6, 0.0f);
        return;
    }
    mFader.FadeUpdate(seconds);
    if (mFader.IsFadingIn() || mFader.IsFadingOut()) {
        mPane->SetAlpha(mFader.GetFadeOpacity());
    } else if (mFader.IsFadedOut()) {
        OwnerSetNextState(6, 0.0f);
    } else if (GetStateMachine()->GetTimeInState() >= 6.0f) {
        mFader.FadeOut(1.0f);
    }
}
