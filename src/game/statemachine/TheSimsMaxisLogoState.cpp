#include "game/statemachine/TheSimsMaxisLogoState.h"
#include "game/ui/core/Wrapper.h"
#include "game/misc/BackgroundPane.h"
#include "engine/manager/EFontManager.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"
#include "common/EGlobal.h"

TheSimsMaxisLogoState::~TheSimsMaxisLogoState()
{
}

// Wii: StateMachineState::Startup and the controller monitor first.
void TheSimsMaxisLogoState::Startup()
{
    mWrapper = new Wrapper("");
    mWrapper->WrapperStartup(0);
    if (_globals.mFont)
        Wrapper::SetDefaultFont(_globals.mFont);
    else
        Wrapper::SetDefaultFont((ERFont *)_fontman.AddRef(_globals.GetGameFontID(), 0, 0));
    mPane = new BackgroundPane(0, 1, 0, 1);
    mWrapper->AddPane(mPane);
    mPane->SetBackgroundShader(0x2A07C8B5);
    OwnerSetNextState(6, 0.0f);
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

// Wii: StateMachineState::Draw first. A black screen, then the wrapper's panes.
void TheSimsMaxisLogoState::Draw(ERC *erc)
{
    _globals.mDefaultShader->Select(erc, 0);
    erc->Rect(EVec2(0.0f), EVec2(1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), EVec4(0.0f, 0.0f, 0.0f, 1.0f), 0.0f);
    mWrapper->WrapperDraw(erc);
}
