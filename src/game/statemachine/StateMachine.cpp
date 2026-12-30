#include "game/statemachine/StateMachine.h"
#include "game/GameData.h"

void StateMachine::Startup()
{
}

// Wii calls StateMachineState::Shutdown, Draw and DrawTopmost first; PS2 has no call.
void StateMachine::Shutdown()
{
    mStatus.ShutdownCurState();
}

void StateMachine::Reset()
{
}

void StateMachine::Draw(ERC *erc)
{
    if (IsEnabled())
        mStatus.DrawCurState(erc);
}

void StateMachine::DrawTopmost(ERC *erc)
{
    if (_gd.mDrawTopmost) {
        if (IsEnabled())
            mStatus.DrawTopmostCurState(erc);
    }
}

void StateMachine::SetNextState(int id, float seconds)
{
    StateMachineState *state = FindStateById(id);
    if (state)
        mStatus.SetNextState(state, seconds);
}

void StateMachine::CallState(int id)
{
    StateMachineState *state = FindStateById(id);
    if (state)
        mCallState = state;
}

void StateMachine::ReturnFromState(int value)
{
    mReturnValuePending = value;
    mReturning = 1;
}

StateMachineState *StateMachine::FindStateById(int id)
{
    for (StateMachineState **it = mStates.begin(); it != mStates.end(); ++it) {
        StateMachineState *state = *it;
        if (state->GetStateId() == id)
            return state;
    }
    return 0;
}

StateMachineState *StateMachine::FindState(const StateMachineState *state)
{
    for (StateMachineState **it = mStates.begin(); it != mStates.end(); ++it) {
        if (*it == state)
            return *it;
    }
    return 0;
}

void StateMachine::SetState(StateMachineState *state)
{
    mStatus.SetState(state);
    ResetReturnVal();
}

void StateMachine::PushStatus()
{
    StateMachineStatus *status = new StateMachineStatus;
    *status = mStatus;
    mStatusStack.push(status);
}

void StateMachine::PopStatus()
{
    StateMachineStatus *status = mStatusStack.top();
    mStatus = *status;
    mStatusStack.pop();
    delete status;
}

// Wii: SetNextState(0, 0) and begin/end are calls there; the swap with an empty vector
// that has a named allocator, in a do-while (0), frees the storage (the name is gone on PS2).
void StateMachine::DeleteAllStates()
{
    mStatus.ShutdownCurState();
    mStatus.SetNextState(0, 0.0f);
    for (StateMachineState **it = mStates.begin(); it != mStates.end(); ++it) {
        delete *it;
        *it = 0;
    }
    do {
        (eastl::vector<StateMachineState *, eastl::allocator>(eastl::allocator("StateMachine"))).swap(mStates);
    } while (0);
}

void StateMachineStatus::StatusReset()
{
    mCurState = 0;
    mNextState = 0;
    mLastState = 0;
    mCallingState = 0;
    mSecondsBeforeNextState = 0.0f;
    mSecondsInCurState = 0.0f;
}

// Setting the state it is already in resets it; otherwise the old one shuts down and the new
// one starts with its clock at zero.
void StateMachineStatus::SetState(StateMachineState *state)
{
    if (state == mCurState) {
        if (state)
            state->Reset();
        return;
    }
    if (mCurState)
        mCurState->Shutdown();
    mLastState = mCurState;
    mCurState = state;
    if (state) {
        state->Startup();
        mSecondsInCurState = 0.0f;
    }
}

void StateMachineStatus::AddToSecondsBeforeNextState(float seconds)
{
    if (mSecondsBeforeNextState > 0.0f) {
        mSecondsBeforeNextState += seconds;
        if (mSecondsBeforeNextState < 0.0f)
            mSecondsBeforeNextState = 0.0f;
    }
}

void StateMachineStatus::AddToSecondsInCurState(float seconds)
{
    mSecondsInCurState += seconds;
}

void StateMachineStatus::ShutdownCurState()
{
    if (mCurState) {
        mCurState->Shutdown();
        mCurState = 0;
    }
}

void StateMachineStatus::UpdateCurState(float seconds)
{
    if (mCurState)
        mCurState->Update(seconds);
}

void StateMachineStatus::DrawCurState(ERC *erc)
{
    if (mCurState)
        mCurState->Draw(erc);
}

void StateMachineStatus::DrawTopmostCurState(ERC *erc)
{
    if (mCurState)
        mCurState->DrawTopmost(erc);
}

StateMachine *StateMachineManager::FindMachine(const StateMachine *machine)
{
    for (StateMachine **it = mMachines.begin(); it != mMachines.end(); ++it) {
        if (*it == machine)
            return *it;
    }
    return 0;
}

void StateMachineManager::Startup()
{
    s_pStateMachineManager = new StateMachineManager;
}

void StateMachineManager::Shutdown()
{
    if (s_pStateMachineManager)
        s_pStateMachineManager->RemoveAllMachines();
    s_pStateMachineManager = 0;
}

// Wii: UpdateMachines calls UpdateMachine on the instance; PS2 inlines it. Draw and
// DrawTopmost the same.
void StateMachineManager::UpdateMachines(float seconds)
{
    StateMachineManager *manager = s_pStateMachineManager;
    if (manager) {
        for (StateMachine **it = manager->mMachines.begin(); it != manager->mMachines.end(); ++it)
            (*it)->Update(seconds);
    }
}

void StateMachineManager::DrawMachines(ERC *erc)
{
    StateMachineManager *manager = s_pStateMachineManager;
    if (manager) {
        for (StateMachine **it = manager->mMachines.begin(); it != manager->mMachines.end(); ++it)
            (*it)->Draw(erc);
    }
}

void StateMachineManager::DrawTopmostMachines(ERC *erc)
{
    StateMachineManager *manager = s_pStateMachineManager;
    if (manager) {
        for (StateMachine **it = manager->mMachines.begin(); it != manager->mMachines.end(); ++it)
            (*it)->DrawTopmost(erc);
    }
}

// Pushes a called state, pops one that returned, then enters the next. A state entered here
// updates in this frame only when its mUpdateOnEnter is set.
void StateMachine::Update(float seconds)
{
    if (IsEnabled() && !mPausedUpdate) {
        mFrameDeltaTime = seconds;
        mStatus.AddToSecondsInCurState(seconds);
        int entered = 0;
        while (mCallState) {
            StateMachineState *next = mCallState;
            mCallState = 0;
            StateMachineState *caller = mStatus.mCurState;
            PushStatus();
            mStatus.StatusReset();
            mStatus.SetCallingState(caller);
            SetState(next);
            mReturnVal = 0;
            entered = 1;
        }
        if (mReturning) {
            StateMachineState *last = mStatus.mCurState;
            mStatus.ShutdownCurState();
            PopStatus();
            mStatus.mLastState = last;
            mReturnVal = mReturnValuePending;
            mReturning = 0;
        }
        mStatus.AddToSecondsBeforeNextState(seconds);
        while (mStatus.mNextState && mStatus.mSecondsBeforeNextState == 0.0f) {
            StateMachineState *next = mStatus.mNextState;
            entered = 1;
            mStatus.mNextState = 0;
            mStatus.SetState(next);
        }
        if (entered)
            mStatus.mCurState->Reset();
        if (!entered || mStatus.mCurState->mUpdateOnEnter)
            mStatus.UpdateCurState(seconds);
    }
}
