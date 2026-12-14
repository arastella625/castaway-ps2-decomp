#include "game/statemachine/PreGameSetupState.h"
#include "game/GameData.h"

void PreGameSetupState::Shutdown()
{
}

void PreGameSetupState::Draw(ERC *a)
{
}

void PreGameSetupState::Reset()
{
    _gd.SetBlackGraphicsBackgroundColor();
}
