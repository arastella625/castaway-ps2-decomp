#include "game/statemachine/TheSimsWiiNunchuckRequiredState.h"
#include "game/ui/core/Wrapper.h"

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
