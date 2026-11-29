#include "game/statemachine/TheSimsMaxisLogoState.h"
#include "game/ui/core/Wrapper.h"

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
