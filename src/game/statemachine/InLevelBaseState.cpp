#include "game/statemachine/InLevelBaseState.h"
#include "common/EGlobal.h"
#include "game/interactor/InteractorManager.h"
#include "game/level/EResource.h"
#include "game/GameData.h"
#include "game/statemachine/EGameState.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/UIDB.h"
#include "game/interactor/Interactor.h"

InLevelBaseState::InLevelBaseState(int id)
    : StateMachineFlow(id, 0x46494E4C) // 'FINL'
{
    mUI[0] = 0;
    mUI[1] = 0;
    mUI[2] = 0;
    mUI[3] = 0;
    mUI[4] = 0;
    mUI[5] = 0;
    mUI[6] = 0;
    mUI[7] = 0;
    field_0x130 = 0;
    field_0x134 = 0;
    field_0x138 = 0;
    field_0x13c = 0;
    field_0x140 = 0;
    field_0x144 = 0;
    mResource = 0;
    field_0x14c = 0;
    field_0x150 = 0;
}

// Wii calls the empty StateMachineState::Reset first and, after SetInLevel, has the HUD's
// pause menu switched off (H2DTarget::SetPauseMenuActive); PS2 has neither call.
void InLevelBaseState::Reset()
{
    field_0x150 = 0;
    field_0x14c = 0;
    field_0x144 = 0;
    RESOURCE_DELREF(mResource);
    _gd.mInLevel = 1;
    _gd.mG2DShown = 0;
}

// Wii calls StateMachineState::Shutdown first; PS2 has no call.
void InLevelBaseState::Shutdown()
{
    delete _gd.mHudTarget;
    _gd.mHudTarget = 0;
    field_0x144 = 0;
    RESOURCE_DELREF(mResource);
    _gd.mInLevel = 0;
}

// Wii calls StateMachineState::Draw first; PS2 has no call.
void InLevelBaseState::Draw(ERC *erc)
{
    if (_gd.mDrawGameStates) {
        g_pGameStateMan->Draw(erc);
    }
}

// The eight in order, then the resource, then the ninth.
InLevelBaseState::~InLevelBaseState()
{
    delete mUI[0];
    mUI[0] = 0;
    delete mUI[1];
    mUI[1] = 0;
    delete mUI[2];
    mUI[2] = 0;
    delete mUI[3];
    mUI[3] = 0;
    delete mUI[4];
    mUI[4] = 0;
    delete mUI[5];
    mUI[5] = 0;
    delete mUI[6];
    mUI[6] = 0;
    delete mUI[7];
    mUI[7] = 0;
    field_0x144 = 0;
    RESOURCE_DELREF(mResource);
    delete field_0x130;
    field_0x130 = 0;
}

void InLevelBaseState::SavePlayerInteractorState() const
{
    if (InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, 1))
        _globals.field_0x170[0] = 1;
    else
        _globals.field_0x170[0] = 0;
}

void InLevelBaseState::HandleFlowToIngameDialog()
{
    AcceptFlowRequest();
    InteractorModule::Interactor *interactor
        = InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, -1);
    if (interactor)
        interactor->ResetInputState();
    UIDB::UIDBSetInt("DisableAnalogNavigation", 0);
}
