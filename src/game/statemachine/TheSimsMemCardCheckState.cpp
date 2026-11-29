#include "game/statemachine/TheSimsMemCardCheckState.h"
#include "game/statemachine/UIObjectBase.h"

TheSimsMemCardCheckState::~TheSimsMemCardCheckState()
{
}

// Wii: a tail call to StateMachineState::Shutdown; PS2 frees the UI object instead.
void TheSimsMemCardCheckState::Shutdown()
{
    delete mUI;
    mUI = 0;
}
