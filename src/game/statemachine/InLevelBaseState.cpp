#include "game/statemachine/InLevelBaseState.h"
#include "game/level/EResource.h"
#include "game/GameData.h"
#include "game/statemachine/EGameState.h"
#include "game/statemachine/UIObjectBase.h"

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

// Wii calls StateMachineState::Shutdown first; PS2 has no call. The HUD is deleted through
// UIObjectBase's virtual destructor (vptr +0x84, flag 3): GameData.h's HUDTarget is still a
// stand-in that doesn't derive from it, hence the cast.
void InLevelBaseState::Shutdown()
{
    delete (UIObjectBase *)_gd.mHudTarget;
    _gd.mHudTarget = 0;
    field_0x144 = 0;
    RESOURCE_DELREF(mResource);
    _gd.mInLevel = 0;
}

// Wii calls StateMachineState::Draw first; PS2 has no call.
void InLevelBaseState::Draw(ERC *erc)
{
    if (_gd.mDrawGameStates) {
        g_pGameStateMan->Draw(erc);
    }
}

// The eight in order, then the resource, then the ninth.
InLevelBaseState::~InLevelBaseState()
{
    delete mUI[0];
    mUI[0] = 0;
    delete mUI[1];
    mUI[1] = 0;
    delete mUI[2];
    mUI[2] = 0;
    delete mUI[3];
    mUI[3] = 0;
    delete mUI[4];
    mUI[4] = 0;
    delete mUI[5];
    mUI[5] = 0;
    delete mUI[6];
    mUI[6] = 0;
    delete mUI[7];
    mUI[7] = 0;
    field_0x144 = 0;
    RESOURCE_DELREF(mResource);
    delete field_0x130;
    field_0x130 = 0;
}
