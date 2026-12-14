#include "game/statemachine/LiveModeInitState.h"
#include "game/statemachine/ProfileLoadStages.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/GameData.h"
#include "game/AptViewer.h"
#include "common/EGlobal.h"
#include "common/HDDThread.h"
#include "engine/manager/EDatasetManager.h"

LiveModeInitState::~LiveModeInitState()
{
}

// Wii calls StateMachineState::Shutdown first.
void LiveModeInitState::Shutdown()
{
    ProfileLoadStages_Log();
}

void LiveModeInitState::Draw(ERC *erc)
{
}

// Wii: StateMachineState::Reset (empty) after SetPriorityLow. The same start as
// ChangeHouseLoadHouse::Reset.
void LiveModeInitState::Reset()
{
    if (g_pBoxX) {
        g_pBoxX->mModeManager.FadeOutMusic(0x20);
        g_pBoxX->mModeManager.FadeOutSFX(0x20);
    }
    GetSoundPlayer()->SetGameMode(3);
    g_hddThread.SetPriorityLow();
    _globals.mAptViewer->SetUseButtonFilters(true);
    field_0x1c = 0;
    SetStage(0);
    _gd.StageInitTiming(0, 0x21);
}

void LiveModeInitState::DatasetFinishAddRefAsync()
{
    _datasetman.EResourceManager::DelRefAsync(field_0x1c, 1);
    field_0x1c = 0;
}
