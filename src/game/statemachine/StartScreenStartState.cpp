#include "game/statemachine/StartScreenStartState.h"
#include "game/statemachine/TheSimsStartScreenStateMachine.h"
#include "engine/manager/EShaderManager.h"
#include "common/HDDThread.h"
#include "game/GameData.h"

// The start screen's background shader. Name ours.
static const u32 kStartScreenShader = 0x7F5ABC2D;

// Wii: StateMachineState::Startup and TRCStateMachine::Monitor(true, 0) first; PS2 has
// neither.
void StartScreenStartState::Startup()
{
    g_hddThread.SetPriorityHigh();
    s_pVars->mTime = 0.0f;
    s_pVars->mBlinkOn = 1;
    s_pVars->mBlinkTime = 0.0f;
    s_pVars->field_0x2c = 1;
    if (s_pVars->field_0x34 == 0.0f)
        _gd.CopyrightFadeIn();
    mBackground = _shaderman.AddRefAsync(kStartScreenShader);
    mLogo = _shaderman.AddRefAsync(_gd.GetLocalizedSims2Logo());
}

// Wii: StateMachineState::Shutdown first.
void StartScreenStartState::Shutdown()
{
    _shaderman.DelRefAsync(kStartScreenShader, 1);
    mBackground = 0;
    _shaderman.DelRefAsync(_gd.GetLocalizedSims2Logo(), 1);
    mLogo = 0;
}
