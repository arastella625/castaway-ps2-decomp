#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/statemachine/LoadingScreenWaitingForLoadState.h"
#include "game/statemachine/LoadingScreenUpdateState.h"
#include "game/statemachine/IrisTransitionStates.h"
#include "game/ui/targets/tsc6/TIRTarget.h"

LoadingScreenStateMachine::~LoadingScreenStateMachine()
{
    s_pSM = 0;
}

void LoadingScreenStateMachine::Update(float seconds)
{
    StateMachine::Update(seconds);
}

u32 LoadingScreenStateMachine::IsReadyToLoad() const
{
    return mReadyToLoad;
}

void LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode mode)
{
    if (s_pSM)
        s_pSM->StartLoad(mode, 0);
}

// The iris is in once the machine is in state 1 or the iris movie says so (Wii: the movie's
// IsTransitionInDone, inlined here).
int LoadingScreenStateMachine::IsIrisTransitionInComplete()
{
    if (GetCurStateId() == 1)
        return 1;
    if (mIris)
        return mIris->mTransInDone;
    return 0;
}

void LssDummyPrintf(const char *format, ...)
{
}

// Wii: StateMachine::Startup (empty) first; SetNextState(0, 0) is inlined on PS2.
void LoadingScreenStateMachine::Startup()
{
    AddState(new LoadingScreenWaitingForLoadState(0));
    AddState(new LoadingScreenUpdateState(1));
    AddState(new IrisTransitionInState(2));
    AddState(new IrisTransitionOutState(3));
    StateMachineState *state = FindStateById(0);
    if (state)
        mStatus.SetNextState(state, 0.0f);
}

void LoadingScreenStateMachine::LoadFinishing()
{
    LoadFinishingInline();
}

int LoadingScreenStateMachine::LoadInProgressOutOfLine()
{
    return LoadInProgress();
}

void LoadingScreenStateMachine::StartLoad(CLoadingScreen::eLoadingScreenMode mode, const char *name)
{
    mMode = mode;
    mReadyToLoad = 1;
    field_0x88 = 0;
    if (GetCurStateId() != 0) {
        if (IsIrisTransitionInProgress()) {
            mReadyToLoad = 0;
            GetSingleton()->IrisTransitionIn();
            {
                StateMachineState *state = FindStateById(2);
                if (state)
                    mStatus.SetNextState(state, 0.0f);
            }
        } else if (IsIrisTransitionOutComplete()) {
            {
                StateMachineState *state = FindStateById(2);
                if (state)
                    mStatus.SetNextState(state, 0.0f);
            }
        }
    }
    CreateLoadingScreen(name);
}
