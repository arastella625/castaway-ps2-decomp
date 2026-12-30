#include "game/statemachine/StateMachineState.h"

void StateMachineState::Startup()
{
}

void StateMachineState::Shutdown()
{
}

void StateMachineState::Reset()
{
}

void StateMachineState::Update(float seconds)
{
}

void StateMachineState::Draw(ERC *a)
{
}

void StateMachineState::DrawTopmost(ERC *a)
{
}

u32 StateMachineState::SetFlag(u32 flag)
{
    u32 old = mBaseCallFlags;
    mBaseCallFlags = old | flag;
    return old;
}
