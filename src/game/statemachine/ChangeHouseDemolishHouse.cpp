#include "game/statemachine/ChangeHouseDemolishHouse.h"
#include "game/GameData.h"
#include "game/statemachine/LoadingScreenStateMachine.h"

ChangeHouseDemolishHouse::~ChangeHouseDemolishHouse()
{
}

// Wii: _gd byte 0x6e, then the loading screen in mode 6.
void ChangeHouseDemolishHouse::Reset()
{
    _gd.mChangeHouseFlag = 0;
    LoadingScreenStateMachine::StartingLoad((CLoadingScreen::eLoadingScreenMode)6);
}
