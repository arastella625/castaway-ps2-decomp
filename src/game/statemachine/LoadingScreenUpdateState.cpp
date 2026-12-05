#include "game/statemachine/LoadingScreenUpdateState.h"

LoadingScreenUpdateState::~LoadingScreenUpdateState()
{
}

// Wii: StateMachineState::Update first; the load is complete when the machine's flag is set
// (Wii IsLoadComplete, a float of the unsigned flag).
void LoadingScreenUpdateState::Update(float seconds)
{
    CLoadingScreen *screen = LoadingScreenStateMachine::GetSingleton()->GetLoadingScreen();
    if (screen)
        screen->Update(seconds);
    float complete = ((LoadingScreenStateMachine *)GetStateMachine())->IsLoadComplete();
    if (complete != 0.0f)
        OwnerSetNextState(3, 0.0f);
}

// Wii: StateMachineState::DrawTopmost first, and the screen's GetMode, whose value is unused.
void LoadingScreenUpdateState::DrawTopmost(ERC *erc)
{
    CLoadingScreen *screen = LoadingScreenStateMachine::GetSingleton()->GetLoadingScreen();
    if (screen) {
        float alpha = 1.0f;
        LssDummyPrintf("  LoadingScreenUpdateState() alpha=%3.1f\n", alpha);
        screen->DrawTopmost(erc, alpha);
    }
}
