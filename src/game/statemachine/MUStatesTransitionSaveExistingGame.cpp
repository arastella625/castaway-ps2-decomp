#include "game/statemachine/MUStatesTransitionSaveExistingGame.h"
#include "game/SimsMemCardWrap.h"

MUStatesTransitionSaveExistingGame::~MUStatesTransitionSaveExistingGame()
{
}

void MUStatesTransitionSaveExistingGame::Reset()
{
    mStage2 = 0;
}

void MUStatesTransitionSaveExistingGame::Draw(ERC *erc)
{
}

// Wii: StateMachineState::Update first. The first update saves to the card cache and returns
// 2; later, a return value of 2 hands 1 back for stage 1 and clears stage 2. PS2 inlines
// ReturnFromState and ResetReturnVal, as in MUStatesTransitionAutoSaveExisting::Update.
void MUStatesTransitionSaveExistingGame::Update(float seconds)
{
    StateMachine *machine = GetStateMachine();
    int result = machine->mReturnVal;
    if (result == 0) {
        if (mStage2 == 0) {
            SimsMemCardWrap::SaveGame(MemoryDevicePort_t((MemoryDevice_t)0x1bc,
                                                         (MemorySaveNum_t)0x14d), false);
            StateMachine *owner = GetStateMachine();
            owner->mReturnValuePending = 2;
            owner->mReturning = 1;
        }
    } else if (result == 1) {
    } else if (result == 2) {
        if (mStage2 == 1) {
            machine->mReturnValuePending = 1;
            machine->mReturning = 1;
        } else if (mStage2 == 2) {
            mStage2 = 0;
            machine->ResetReturnVal();
        }
    }
}
