#include "game/statemachine/ChangeHouseLoadHouse.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/GameData.h"

ChangeHouseLoadHouse::~ChangeHouseLoadHouse()
{
}

// Wii: StateMachineState::Reset (empty) first.
void ChangeHouseLoadHouse::Reset()
{
    if (g_pBoxX) {
        g_pBoxX->mModeManager.FadeOutMusic(0x20);
        g_pBoxX->mModeManager.FadeOutSFX(0x20);
    }
    GetSoundPlayer()->SetGameMode(3);
    field_0x1c = 0;
    SetStage(0);
    _gd.StageInitTiming(0, 0x1b);
}
