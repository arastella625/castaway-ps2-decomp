#include "game/statemachine/TheSimsMainMenuState.h"
#include "game/GameData.h"
#include "common/EGlobal.h"
#include "common/HDDThread.h"

TheSimsMainMenuState::~TheSimsMainMenuState()
{
}

void TheSimsMainMenuState::Draw(ERC *erc)
{
}

// Wii: SetPriorityHigh, ClearPlayerCheats (inlined), then StateMachineState::Startup.
void TheSimsMainMenuState::Startup()
{
    g_hddThread.SetPriorityHigh();
    _globals.ClearPlayerCheats();
}

// Wii also resets the unmapped controller read first.
void TheSimsMainMenuState::Shutdown()
{
    delete _gd.mMainMenuUI;
    _gd.mMainMenuUI = 0;
}
