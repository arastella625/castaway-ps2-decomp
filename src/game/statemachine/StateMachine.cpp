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

#ifdef NON_MATCHING
// 14 of 61 words by verify.py, 60 of 61 aligned by dr.ps1: only one alignment nop moves. The
// game pads before the label after the delete loop (0x264484), we pad before the empty
// DoDestroyValues loop of the swapped-out vector. The same nop parks
// WrapperPaneBase::DeleteItemList and ERDataset::Deallocate, which use the same swap idiom, so
// the cause is probably in eastl.h's ~vector or DoDestroyValues, not here. Tried: this, the
// loop inside do { } while (0) (18 words, the prologue reorders), a named temporary.
// Wii: SetNextState(0, 0) and begin/end are calls there; the swap with an empty vector
// that has a named allocator frees the storage (the name is gone on PS2).
void StateMachine::DeleteAllStates()
{
    mStatus.ShutdownCurState();
    mStatus.SetNextState(0, 0.0f);
    for (StateMachineState **it = mStates.begin(); it != mStates.end(); ++it) {
        delete *it;
        *it = 0;
    }
    (eastl::vector<StateMachineState *, eastl::allocator>(eastl::allocator("StateMachine"))).swap(mStates);
}
#endif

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
