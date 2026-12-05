#include "game/statemachine/TheSimsWiiNunchuckRequiredState.h"
#include "game/ui/core/Wrapper.h"
#include "game/misc/WrapperPaneBase.h"

TheSimsWiiNunchuckRequiredState::~TheSimsWiiNunchuckRequiredState()
{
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
