#include "game/statemachine/CreateASimBaseState.h"
#include "engine/graphics/ERShader.h"

void CreateASimBaseState::Draw(ERC *a)
{
}

// Wii calls StateMachineState::Shutdown first.
void CreateASimBaseState::Shutdown()
{
    ERShader::SetDefaultShaderState(0);
}
