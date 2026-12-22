#include "game/statemachine/ELiveMode.h"
#include "game/CameraDirector.h"
#include "common/EGlobal.h"
#include "game/GameData.h"
#include "game/interactor/CameraManager.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/ObjectModule.h"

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

// Whether the house is one of three; the numbers are the Wii's too. Name ours.
static inline bool IsSpecialHouse()
{
    if (_globals.mCasMode)
        return false;
    int house = Globs::pNghResFile->GetCurrentHouse() - 1;
    return house == 2 || house == 10 || house == 11;
}

// The intro ends once a family member is awake and in sight. Nothing uses the test of the house: the
// Wii keeps its compares, and PS2 only the load of mCasMode.
bool ELiveMode::EndIntroCamera(CameraDirector *camera, ESimsCam *cam) const
{
    bool end = false;
    if (camera && GetObjectModule()->IsFamilyMemberAwakeAndVisible())
        end = true;
    if (end) {
        IsSpecialHouse();
        camera->Enable();
        camera->ReleaseToGameCamera();
        if (cam)
            cam->SetActiveNoiseSetting(kCameraNoiseNone);
    }
    return end;
}
