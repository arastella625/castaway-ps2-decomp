#include "game/statemachine/TheSimsWiiNunchuckRequiredState.h"
#include "game/ui/core/Wrapper.h"
#include "game/misc/BackgroundPane.h"
#include "engine/manager/EFontManager.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"
#include "common/EGlobal.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"

TheSimsWiiNunchuckRequiredState::~TheSimsWiiNunchuckRequiredState()
{
}

// Wii: sets the background shader here; PS2 leaves for state 3 at once.
void TheSimsWiiNunchuckRequiredState::Startup()
{
    OwnerSetNextState(3, 0.0f);
    mWrapper = new Wrapper("");
    mWrapper->WrapperStartup(0);
    if (_globals.mFont)
        Wrapper::SetDefaultFont(_globals.mFont);
    else
        Wrapper::SetDefaultFont((ERFont *)_fontman.AddRef(_globals.GetGameFontID(), 0, 0));
    mPane = new BackgroundPane(0, 1, 0, 1);
    mWrapper->AddPane(mPane);
}

void TheSimsWiiNunchuckRequiredState::Shutdown()
{
    mWrapper->WrapperShutdown();
    delete mWrapper;
    mWrapper = 0;
    mPane = 0;
}

// Wii: StateMachineState::Reset first.
void TheSimsWiiNunchuckRequiredState::Reset()
{
    mWrapper->WrapperReset();
    mPane->EnableDraw();
    mFader.FadeActivate();
    mPane->SetAlpha(1.0f);
}

// Wii: StateMachineState::Draw first. A black screen, then the wrapper's panes.
void TheSimsWiiNunchuckRequiredState::Draw(ERC *erc)
{
    _globals.mDefaultShader->Select(erc, 0);
    erc->Rect(EVec2(0.0f), EVec2(1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), EVec4(0.0f, 0.0f, 0.0f, 1.0f), 0.0f);
    mWrapper->WrapperDraw(erc);
}

// Wii: StateMachineState::Update first. The pane follows the fade and the state ends when it is
// out. Any button after a second and a half, or a minute, starts the fade; until then the
// picture changes every five seconds.
void TheSimsWiiNunchuckRequiredState::Update(float seconds)
{
    mFader.FadeUpdate(seconds);
    if (mFader.IsFadingIn() || mFader.IsFadingOut()) {
        mPane->SetAlpha(mFader.GetFadeOpacity());
    } else if (mFader.IsFadedOut()) {
        OwnerSetNextState(0, 0.0f);
    } else {
        if (GetStateMachine()->GetTimeInState() >= 1.5f) {
            EController *controller = _pCtrlMan->GetPlayerController();
            if (controller->GetBtnResultAny(controller->GetBtnDownMask(0), false, 0xffff)) {
                mFader.FadeOut(1.0f);
                return;
            }
        }
        if (GetStateMachine()->GetTimeInState() >= 60.0f) {
            mFader.FadeOut(1.0f);
            return;
        }
        switch ((u32)(GetStateMachine()->GetTimeInState() * 0.2f)) {
        case 0:
        case 2:
            mPane->ReleaseBackgroundShader();
            mPane->SetBackgroundShader(mShaderOn);
            break;
        case 1:
        default:
            mPane->ReleaseBackgroundShader();
            mPane->SetBackgroundShader(mShaderOff);
            break;
        }
    }
}
