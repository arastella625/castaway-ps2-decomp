#include "game/statemachine/CreateASimBaseState.h"
#include "engine/graphics/ERShader.h"
#include "common/EGlobal.h"
#include "common/HDDThread.h"
#include "game/animation/AdultMaleSimAnimator.h"

// Wii ends with StateMachineState::Startup, which is empty; PS2 has no call.
void CreateASimBaseState::Startup()
{
    _globals.TraceStallTimer("CreateASimBaseState::Startup 1");
    g_hddThread.SetPriorityHigh();
    AdultMaleSimAnimator::CreateBoneTranslationTable();
    _globals.TraceStallTimer("CreateASimBaseState::Startup 2");
}

void CreateASimBaseState::Reset()
{
    ResetInline();
}

void CreateASimBaseState::Draw(ERC *a)
{
}

// Wii calls StateMachineState::Shutdown first.
void CreateASimBaseState::Shutdown()
{
    ERShader::SetDefaultShaderState(0);
}
