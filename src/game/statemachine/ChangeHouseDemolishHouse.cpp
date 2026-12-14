#include "game/statemachine/ChangeHouseDemolishHouse.h"
#include "game/GameData.h"
#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/PlumbBob.h"

ChangeHouseDemolishHouse::~ChangeHouseDemolishHouse()
{
}

// Wii: _gd byte 0x6e, then the loading screen in mode 6.
void ChangeHouseDemolishHouse::Reset()
{
    _gd.mChangeHouseFlag = 0;
    LoadingScreenStateMachine::StartingLoad((CLoadingScreen::eLoadingScreenMode)6);
}

// Wii: StateMachineState::Update (empty) first, and IsFadedIn where PS2 asks the iris.
void ChangeHouseDemolishHouse::Update(float seconds)
{
    if (LoadingScreenStateMachine::GetSingleton()->IsIrisTransitionInComplete()) {
        _gd.mLoadInfo->SetDontDraw(true);
        GetSimulator()->SetMode(0);
        GetSimulator()->Pause();
        PlumbBob::ShutdownAll();
        GetObjectModule()->KillAllObjects();
        OwnerSetNextState(1, 0.0f);
    }
}
