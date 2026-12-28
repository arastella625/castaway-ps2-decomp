#include "game/statemachine/CreateASimBaseState.h"
#include "engine/graphics/ERShader.h"
#include "common/EGlobal.h"
#include "common/HDDThread.h"
#include "game/animation/AdultMaleSimAnimator.h"
#include "engine/manager/EFlashManager.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/ui/targets/cas/CASTargetTSC6.h"

// The Create-a-Sim screens' Flash file. Name ours.
static const u32 kCasFlash = 0xBA2F3A39;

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

// Leaves Create-a-Sim: the screens go, and the music fades.
void CreateASimBaseState::OnBackOut()
{
    if (!_gd.field_0x48)
        return;
    if (!_gd.field_0x48->IsShuttingDown())
        _gd.field_0x48->Shutdown();
    if (!_gd.field_0x48->IsShutdown())
        return;
    AcceptFlowRequest();
    delete _gd.field_0x48;
    _gd.field_0x48 = 0;
    delete _gd.field_0x58;
    _gd.field_0x58 = 0;
    _flashman.AddRef(kCasFlash, 0, 0);
    _flashman.DelRef(kCasFlash, 1);
    field_0x84 = 1;
    if (g_pBoxX) {
        g_pBoxX->mModeManager.FadeOutMusic(0x20);
        g_pBoxX->mModeManager.FadeOutSFX(0x20);
    }
    GetSoundPlayer()->SetGameMode(2);
}
