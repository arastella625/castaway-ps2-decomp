#include "game/statemachine/TheSimsEnterMainMenuState.h"
#include "common/EGlobal.h"
#include "engine/core/Background.h"
#include "engine/graphics/EGraphics.h"
#include "engine/manager/EAudioSampleManager.h"
#include "engine/manager/EDatasetManager.h"
#include "game/BG.h"
#include "game/animation/QTimer.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/ui/core/OptionsRecon.h"
#include "game/CopyrightTime.h"

// Wii's name, a function like the others in BG.h; inlined on PS2.
static inline void BGCall_SetDefaults()
{
    BG::Start();
    _pBackground->ExecuteRoutine(BGExec_SetDefaults);
}

// The dataset the menu, the front end and the game share. Name ours.
static const u32 kCommonDataset = 0x5012E600;

// Wii: StateMachineState::Update first. The stages reference the menu's sounds, load the common
// dataset, set the defaults on the background thread and drop the menu's own dataset.
void TheSimsEnterMainMenuState::Update(float seconds)
{
    bool done = false;
    QTimer timer;
    int stage = GetStage();
    _gd.StageStartFrame();
    switch (stage) {
    case 0:
        NextStage();
        // fall through
    case 1:
        _pAudiosampleman->AddRefAsync(0x64AC15);
        _pAudiosampleman->AddRefAsync(0x374BDCEA);
        _pAudiosampleman->AddRefAsync(0x48AE94F);
        _pAudiosampleman->AddRefAsync(0xCB2FA7CD);
        _pAudiosampleman->AddRefAsync(0x5D6996BB);
        _pAudiosampleman->AddRefAsync(0x2AAFF358);
        _pAudiosampleman->AddRefAsync(0x212EDD24);
        _pAudiosampleman->AddRefAsync(0xAE80F928);
        _pAudiosampleman->AddRefAsync(0xCD34ABDC);
        _pAudiosampleman->AddRefAsync(0x76D81C2A);
        if (!_datasetman.GetRef(kCommonDataset)) {
            _datasetman.EResourceManager::AddRefAsync(kCommonDataset);
            NextStage();
        } else if (!gFixedWorld) {
            NextStage();
        } else {
            NextStage(3);
        }
        break;
    case 2:
        if (!_datasetman.GetRef(kCommonDataset))
            break;
        NextStage();
        // fall through
    case 3:
        if (BGCall_IsComplete()) {
            BGCall_SetDefaults();
            NextStage();
        }
        break;
    case 4:
        if (BGCall_IsComplete()) {
            if (_globals.mEnableSound)
                GetSoundPlayer()->SetOldFXVolume(_globals.mOptionsRecon->GetSFXVolume());
            _pGfx->DisplayTiming(_globals.mDisplayPerformanceMetrics, EVec2(0.05f));
            NextStage();
        }
        break;
    case 5:
        if (mMenuId) {
            if (!_datasetman.GetRef(mMenuId))
                break;
            _datasetman.EResourceManager::DelRef(mMenuId, 1);
        }
        NextStage();
        // fall through
    case 6:
        OwnerSetNextState(9, 0.0f);
        done = true;
        NextStage();
        break;
    default:
        return;
    }
    _gd.CopyrightUpdate();
    _gd.StageEndFrame("TheSimsEnterMainMenuState::Update()", stage, GetStage());
    if (done) {
        if (!field_0x1c)
            _gd.StageEnd("TheSimsEnterMainMenuState::Update()", "Startup", false);
        else
            _gd.StageEnd("TheSimsEnterMainMenuState::Update()", "Restart", false);
        field_0x1c = 1;
        GetSoundPlayer()->SetGameMode(2);
    }
}
