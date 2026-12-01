#include "game/interactor/SocialModeInteractor.h"
#include "game/interactor/InteractorVisualizer.h"
#include "common/EGlobal.h"
#include "game/simulator/core/Interaction.h"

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
