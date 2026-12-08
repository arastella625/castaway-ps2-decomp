#include "game/statemachine/LoadingScreenStateMachine.h"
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
