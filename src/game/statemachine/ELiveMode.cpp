#include "game/statemachine/ELiveMode.h"
#include "game/CameraDirector.h"
#include "game/GameData.h"

// Wii: clears _gd's pointer to the mode, then EGameState's destructor and operator delete,
// which PS2 inlines.
ELiveMode::~ELiveMode()
{
    _gd.mLoadInfo = 0;
}

// Wii: SetLockState, Disable, SetDontDraw and SetIsIntroPlaying, each a call there.
void ELiveMode::TriggerIntroCamera(CameraDirector *camera)
{
    field_0xc = 1;
    if (camera) {
        camera->SetLockState();
        camera->Disable();
        SetDontDraw(true);
        camera->SetIsIntroPlaying(true);
    }
}

void ELiveMode::PauseAllSounds()
{
}
