#include "game/statemachine/EGameState.h"
#include "common/EGlobal.h"

void EGameState::PauseAllSounds()
{
}

EGameStateMan::EGameStateMan() : mStates(true)
{
    mCurrent = 0;
}

EGameStateMan::~EGameStateMan()
{
}

void EGameStateMan::AddState(EGameState *state)
{
    mStates.AddTail(state);
    state->mManager = this;
}

// The old mode is told which comes next before the new one starts; an unknown id changes nothing.
void EGameStateMan::SetState(EGameStateId id)
{
    for (NLIteratorPtrType *node = mStates.Head(); node; node = node->mNext) {
        EGameState *state = mStates.GetValue(node);
        if (state->GetState() == id) {
            if (mCurrent)
                mStates.GetValue(mCurrent)->Reset(id);
            mCurrent = node;
            EGameStateId *current = (EGameStateId *)&_globals.mGameStateId;
            *current = id;
            state->Init(*current);
            break;
        }
    }
}

// Wii: TNodeList<EGameState *>::DeleteAll, inlined on PS2. From the tail, and only when the list
// was made with its flag set.
static inline void DeleteAll(TNodeList<EGameState *> &states)
{
    ENodeListNode *node = states.mList.Tail();
    while (node) {
        ENodeListNode *last = node->mLast;
        EGameState *state = (EGameState *)node->mData;
        if (states.field_0x8)
            delete state;
        node = last;
    }
    states.RemoveAll();
}

void EGameStateMan::DeleteAllStates()
{
    if (mCurrent)
        mStates.GetValue(mCurrent)->Reset(0);
    mCurrent = 0;
    DeleteAll(mStates);
    _globals.Reset();
}
