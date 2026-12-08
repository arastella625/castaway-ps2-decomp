#include "game/interactor/SocialModeInteractor.h"
#include "game/interactor/InteractorVisualizer.h"
#include "common/EGlobal.h"
#include "game/simulator/core/Interaction.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/interactor/InteractorManager.h"
#include "game/GameData.h"
#include "game/simulator/core2/cXPerson.h"

InteractorModule::SocialModeInteractor::~SocialModeInteractor()
{
}

void InteractorModule::SocialModeInteractor::OnCreate()
{
    mInteractionIndex = -1;
}

void InteractorModule::SocialModeInteractor::OnDestroy()
{
}

void InteractorModule::SocialModeInteractor::ResetChosenAction()
{
    mInteractionIndex = -1;
}

// The external filter passes everything but the right stick and the d-pad's left and right
// (button 0x800 and command 9 taken out again); the internal one starts empty.
void InteractorModule::SocialModeInteractor::OnStart(const InteractorParams *params)
{
    mPlayer = params->mPlayer;
    ResetChosenAction();
    EController *controller = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    mFilter0 = controller->AddFilter(0xFF0F5FF3, "Social Mode: external ctrl filter EXCLUDING right analog stick and DPAD left,right", 100);
    controller->RemoveBtnFromFilter(mFilter0, 0x800);
    controller->RemoveCmdFromFilter(mFilter0, 9);
    mFilter1 = controller->AddFilter(0, "Social Mode: internal ctrl filter", 100);
    ResetInputState();
}

// Closes the HUD's menu, drops both filters and ends the player's input session.
// The cursor follows the player's Sim.
void InteractorModule::SocialModeInteractor::Update(float seconds)
{
    Interactor::Update(seconds);
    mPos = _globals.mPlayerPerson->mAnimator->GetEngineFormatPos();
}

void InteractorModule::SocialModeInteractor::OnStop()
{
    if (_gd.mHudTarget)
        _gd.mHudTarget->CloseMenu(false);
    EController *controller = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    controller->RemoveFilter(mFilter1);
    controller->RemoveFilter(mFilter0);
    InteractorManager::GetInputManager()->CloseSession(mPlayer);
}

void InteractorModule::SocialModeInteractor::GetInteractorInfo(InteractorModule::InteractorInfo &a)
{
}

void InteractorModule::SocialModeInteractor::OnCommandPressed(InteractorInputManager::InteractorCommand command, float value)
{
}

void InteractorModule::SocialModeInteractor::OnCommandReleased(InteractorInputManager::InteractorCommand command)
{
}

void InteractorModule::SocialModeInteractor::OnCommandUpdate(InteractorInputManager::InteractorCommand command, float value)
{
}

// Wii: Interactor::ResetInputState, then the byte at 0x31. PS2 inlines the base.
void InteractorModule::SocialModeInteractor::ResetInputState()
{
    mAxis[0] = mAxis[1] = EVec2(0.0f);
    field_0x48 = 1;
    field_0x44 = 1;
    field_0x30 = 0;
}

void InteractorModule::SocialModeInteractor::Draw(InteractorModule::InteractorVisualizer &a)
{
}

float InteractorModule::SocialModeInteractor::GetSelectionRadius()
{
    return 0.0f;
}

int InteractorModule::SocialModeInteractor::ChooseAction(Interaction *action)
{
    if (action == 0) {
        mInteractionIndex = -2;
        return 1;
    }
    mInteractionIndex = action->GetTreeTabEntryIndex();
    return 1;
}

// Wii: visualizer.PreDraw(*this), inlined on PS2: the player's draw entry gets the player and
// the cursor position, then goes into the house's draw table.
void InteractorModule::SocialModeInteractor::PreDraw(InteractorVisualizer &visualizer)
{
    visualizer.mOrderData[GetPlayerId()]->mPlayer = GetPlayerId();
    visualizer.mOrderData[GetPlayerId()]->mPos = GetPos();
    _globals.mHouse->InsertHouseObject(visualizer.mOrderData[GetPlayerId()]);
}
