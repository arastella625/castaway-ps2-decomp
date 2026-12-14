#include "game/statemachine/IrisTransitionStates.h"
#include "game/statemachine/LoadingScreenStateMachine.h"

IrisTransitionInState::~IrisTransitionInState()
{
}

IrisTransitionOutState::~IrisTransitionOutState()
{
}

// Wii: it also stops the reset watch and the home button, then StateMachineState::Startup.
void IrisTransitionInState::Startup()
{
    LoadingScreenStateMachine::GetSingleton()->CreateIris();
}

void IrisTransitionInState::Shutdown()
{
}

// Wii: StateMachineState::Startup first.
void IrisTransitionOutState::Startup()
{
    LoadingScreenStateMachine::GetSingleton()->DeleteIris();
    LoadingScreenStateMachine::GetSingleton()->CreateIris();
}

// Wii: StateMachineState::DrawTopmost first.
void IrisTransitionOutState::DrawTopmost(ERC *erc)
{
    if (!LoadingScreenStateMachine::GetSingleton()->IsIrisTransitionInProgress()) {
        CLoadingScreen *screen = LoadingScreenStateMachine::GetSingleton()->GetLoadingScreen();
        if (screen)
            screen->DrawTopmost(erc, 1.0f);
    }
}

// Wii: StateMachineState::Shutdown first, and the reset watch and home button after.
void IrisTransitionOutState::Shutdown()
{
    LoadingScreenStateMachine::GetSingleton()->DeleteIris();
}

inline float IrisTransitionInState::IsLoadComplete()
{
    return ((LoadingScreenStateMachine *)GetStateMachine())->IsLoadComplete();
}

// Wii: StateMachineState::Update first. Once the load is over or the iris has closed, state 1
// shows the loading screen; until then, the iris starts as soon as its movie has loaded.
void IrisTransitionInState::Update(float seconds)
{
    if (IsLoadComplete() != 0.0f || LoadingScreenStateMachine::GetSingleton()->IsIrisTransitionInCompleteInline()) {
        LoadingScreenStateMachine::GetSingleton()->LoadStarted();
        OwnerSetNextState(1, 0.0f);
    } else if (LoadingScreenStateMachine::GetSingleton()->IsIrisLoaded()
               && !LoadingScreenStateMachine::GetSingleton()->IsIrisTransitionInProgress()) {
        LoadingScreenStateMachine::GetSingleton()->IrisTransitionIn();
    }
}

// Wii: StateMachineState::Update first. Once the iris has opened, the loading screen goes and
// the machine waits for the next load in state 0.
void IrisTransitionOutState::Update(float seconds)
{
    if (LoadingScreenStateMachine::GetSingleton()->IsIrisTransitionOutComplete()) {
        LoadingScreenStateMachine::GetSingleton()->DeleteLoadingScreen();
        OwnerSetNextState(0, 0.0f);
    } else if (LoadingScreenStateMachine::GetSingleton()->IsIrisLoaded()
               && !LoadingScreenStateMachine::GetSingleton()->IsIrisTransitionInProgress()) {
        LoadingScreenStateMachine::GetSingleton()->IrisTransitionOut();
    } else {
        CLoadingScreen *screen = LoadingScreenStateMachine::GetSingleton()->GetLoadingScreen();
        if (screen)
            screen->Update(seconds);
    }
}
