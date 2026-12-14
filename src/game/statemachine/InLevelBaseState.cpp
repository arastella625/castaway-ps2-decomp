#include "game/statemachine/InLevelBaseState.h"
#include "game/level/EResource.h"
#include "game/GameData.h"

// Wii calls the empty StateMachineState::Reset first and, after SetInLevel, has the HUD's
// pause menu switched off (H2DTarget::SetPauseMenuActive); PS2 has neither call.
void InLevelBaseState::Reset()
{
    field_0x150 = 0;
    field_0x14c = 0;
    field_0x144 = 0;
    RESOURCE_DELREF(mResource);
    _gd.mInLevel = 1;
    _gd.mG2DShown = 0;
}
