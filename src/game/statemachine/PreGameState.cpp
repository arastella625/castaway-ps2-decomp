#include "game/statemachine/PreGameState.h"
#include "game/GameData.h"
#include "game/UIDB.h"

PreGameState::~PreGameState()
{
}

// Wii calls SetGameState(3), the empty StateMachineState::Reset and SetStage(0); PS2 inlines
// the setters and drops the call.
void PreGameState::Reset()
{
    _gd.mGameState = 3;
    UIDB::UIDBSetInt("PlayerNumber", 0);
    field_0x1c = 0;
    SetStage(0);
    _gd.StageInitTiming(0, 3);
}
