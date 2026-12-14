#include "game/statemachine/TheSimsStartScreenStateMachine.h"
#include "common/EGlobal.h"
#include "engine/manager/EControllerManager.h"
#include "engine/manager/EDatasetManager.h"
#include "game/statemachine/StartScreenStartState.h"
#include "game/statemachine/LoadingScreenStateMachine.h"

TheSimsStartScreenStateMachine::~TheSimsStartScreenStateMachine()
{
}

// Wii calls StateMachine::Shutdown; PS2 inlines it to the status's ShutdownCurState.
void TheSimsStartScreenStateMachine::Shutdown()
{
    mStatus.ShutdownCurState();
    DeleteAllStates();
    s_pVars->Shutdown();
    delete s_pVars;
    s_pVars = 0;
}

void TheSimsStartScreenStateMachine::Update(float seconds)
{
    s_pVars->Update(seconds);
    StateMachine::Update(seconds);
}

// Wii calls StateMachine::Reset (empty) after the vars' Reset, and SetNextState(0, 0), which
// PS2 inlines.
void TheSimsStartScreenStateMachine::Reset()
{
    s_pVars->Reset();
    _globals.SetListenFlag(true);
    _pCtrlMan->MapPlayerToController(0);
    StateMachineState *state = FindStateById(0);
    if (state)
        mStatus.SetNextState(state, 0.0f);
}

// Wii calls StateMachine::Startup (empty) first.
void TheSimsStartScreenStateMachine::Startup()
{
    s_pVars = new StartScreenVars;
    AddState(new StartScreenStartState(0));
    _datasetman.PreloadResource("startscreen");
    LoadingScreenStateMachine::LoadFinishingInline();
}
