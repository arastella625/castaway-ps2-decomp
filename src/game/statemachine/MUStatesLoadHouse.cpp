#include "game/statemachine/MUStatesLoadHouse.h"
#include "common/EGlobal.h"
#include "game/EHouse.h"
#include "game/SimsMemCardWrap.h"

MUStatesLoadHouse::~MUStatesLoadHouse()
{
}

void MUStatesLoadHouse::Reset()
{
    mStage2 = 0;
}

void MUStatesLoadHouse::Draw(ERC *erc)
{
}

// Wii: StateMachineState::Update first. Waits a moment, loads the current lot's house from
// the card cache, waits again and returns 2; a return value of 2 clears stage 4. PS2 inlines
// ReturnFromState and ResetReturnVal.
void MUStatesLoadHouse::Update(float seconds)
{
    StateMachine *machine = GetStateMachine();
    int result = machine->mReturnVal;
    if (result == 0) {
        if (mStage2 == 0) {
            mStage2 = 1;
            mTimer = 0.01f;
        } else if (mStage2 == 1) {
            mTimer -= seconds;
            if (!(mTimer > 0.005f))
                mStage2 = 2;
        } else if (mStage2 == 2) {
            SimsMemCardWrap::LoadHouse(_globals.mHouse->GetLotNum());
            mStage2 = 3;
        } else if (mStage2 == 3) {
            mTimer -= seconds;
            if (!(mTimer > 0.0f)) {
                machine->mReturnValuePending = 2;
                machine->mReturning = 1;
            }
        }
    } else if (result == 1) {
    } else if (result == 2) {
        if (mStage2 == 4) {
            mStage2 = 0;
            machine->ResetReturnVal();
        }
    }
}
