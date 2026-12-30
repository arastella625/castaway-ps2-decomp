#ifndef GAME_STATEMACHINE_ELIVEMODEINLINE_H
#define GAME_STATEMACHINE_ELIVEMODEINLINE_H

#include "game/statemachine/ELiveMode.h"
#include "common/EGlobal.h"
#include "engine/utility/EVibrate.h"
#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/statemachine/StateMachine.h"

const int kSimsMachine = 0x53494D53; // 'SIMS'

// Wii: StateMachine::CallState, whose body PS2 inlines here.
inline void CallStateInline(StateMachine *machine, int id)
{
    StateMachineState *state = machine->FindStateById(id);
    if (state)
        machine->mCallState = state;
}

// Wii: two functions; inlined on PS2.
inline void ELiveMode::GotoStartMode()
{
    _globals.field_0x48c = 0;
    SetGoingToNeighborhoodMode(true);
    LoadingScreenStateMachine::StartingLoad(CLoadingScreen::TO_MAIN);
    _globals.mVibrate->StopAllVibration();
}

inline void ELiveMode::ChangeHouse() const
{
    CallStateInline(StateMachineManager::GetManager()->FindMachineById(kSimsMachine), 0x13);
}

#endif
