#include "game/statemachine/ChangeHouseUnloadHouse.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/core/cGZSndSys.h"
#include "game/simulator/core2/Path.h"
#include "game/animation/SAnimator2.h"
#include "engine/effects/EffectsManager.h"
#include "game/interactor/InteractorManager.h"
#include "game/EIFloor.h"
#include "weather/WeatherManager.h"
#include "engine/manager/EShaderManager.h"
#include "engine/graphics/PSystem.h"
#include "game/GameData.h"
#include "common/EGlobal.h"

ChangeHouseUnloadHouse::~ChangeHouseUnloadHouse()
{
}

void ChangeHouseUnloadHouse::Update(float seconds)
{
    OwnerSetNextState(3, 0.0f);
}

extern u32 g_levelShaders[4]; // 0x4928D8
void AptPartialGarbageCollection();

// Wii: UnloadLevelGlobalData, a function in the same unit; inlined on PS2.
inline void UnloadLevelGlobalData()
{
    for (int i = 0; i < 4; i++)
        _shaderman.DelRef(g_levelShaders[i], 1);
    cGZSndSys::FreeUnusedSounds();
    Path::DeallocateAllPathData();
    XRoute::DeallocateAllPathData();
    cXPerson::DeleteCollisionGrid();
    EIFloor::UnloadCeilingShader();
    SAnimator2::DeallocateStaticAnimationElements();
    AptPartialGarbageCollection();
    cFixedWorld *world = GetFixedWorld();
    if (world) {
        world->DeleteArrays();
        world->SetSize(8, 8, false);
    }
}

// Wii: StateMachineState::Reset (empty) after SetGameMode.
void ChangeHouseUnloadHouse::Reset()
{
    if (g_pBoxX) {
        g_pBoxX->mModeManager.FadeOutMusic(0x20);
        g_pBoxX->mModeManager.FadeOutSFX(0x20);
    }
    GetSoundPlayer()->SetGameMode(3);
    Globs::pHouse->SetFamilyToNull();
    if (GetWeatherManager())
        GetWeatherManager()->Suspend();
    _globals.ClearCurHouse();
    _globals.field_0x180 = 0;
    _gd.field_0x88 = 1;
    UnloadLevelGlobalData();
    GetRoomManager()->ResetRoomManager();
    GetObjectFolder()->ClearAllCaches();
    InteractorModule::ShutdownInteractorModule();
    PSystemIsEmpty(g_pParticleSystem);
    PSystemIsEmpty(g_pParticleWeatherSystem);
    PSystemIsEmpty(g_pParticleModelSystem);
    PSystemClean(g_pParticleSystem);
    PSystemClean(g_pParticleWeatherSystem);
    PSystemClean(g_pParticleModelSystem);
    Effects::EffectsManager::GetSingleton()->DeleteAll();
}
