#include "game/statemachine/MUStatesTransitionAutoSaveExisting.h"

MUStatesTransitionAutoSaveExisting::~MUStatesTransitionAutoSaveExisting()
{
}

void MUStatesTransitionAutoSaveExisting::Reset()
{
}

// Wii: StateMachineState::Update first. The first update calls the save state (3); when it
// returns 2, a save this state started returns 2 to the owner's caller, and states 2 and 3
// only clear the return value. PS2 inlines ReturnFromState (written out here, so the
// out-of-line copy in StateMachine.cpp stays checked) and ResetReturnVal.
void MUStatesTransitionAutoSaveExisting::Update(float seconds)
{
    StateMachine *machine = GetStateMachine();
    int result = machine->mReturnVal;
    if (result == 0) {
        OwnerCallState(3);
        mSaveCalled = 1;
    } else if (result == 2) {
        if (mSaveCalled == 1) {
            machine->mReturnValuePending = 2;
            machine->mReturning = 1;
        } else if ((unsigned)(mSaveCalled - 2) < 2) {
            machine->ResetReturnVal();
        }
    }
}
