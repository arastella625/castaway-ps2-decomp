#ifndef GAME_STATEMACHINE_LEVELGLOBALDATA_H
#define GAME_STATEMACHINE_LEVELGLOBALDATA_H

#include "engine/manager/EShaderManager.h"
#include "game/EIFloor.h"
#include "game/animation/SAnimator2.h"
#include "game/simulator/core/cGZSndSys.h"

extern u32 g_levelShaders[4]; // 0x4928D8
void AptPartialGarbageCollection();

// Wii: LoadLevelGlobalData, a function in the state machines' unit; inlined on PS2
// (ChangeHouseLoadHouse::Update). ChangeHouseUnloadHouse.cpp has its opposite.
inline void LoadLevelGlobalData()
{
    AptPartialGarbageCollection();
    cGZSndSys::FreeUnusedSounds();
    for (int i = 0; i < 4; i++)
        _shaderman.AddRef(g_levelShaders[i], 0, 0);
    EIFloor::LoadCeilingShader();
    SAnimator2::InitStaticAnimationElements();
}

#endif
