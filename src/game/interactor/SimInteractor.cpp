#include "game/interactor/SimInteractor.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core2/cXPerson.h"

void InteractorModule::SimInteractor::OnDestroy()
{
    InteractorManager::GetVisualizer()->DestroyResourceSet(*this);
}

// The same body as Interactor's.
void InteractorModule::SimInteractor::GetInteractorInfo(InteractorInfo &info)
{
    info.x = mPos.x;
    info.y = mPos.y;
    info.extents = mExtents;
}

void InteractorModule::SimInteractor::Draw(InteractorVisualizer &visualizer)
{
    visualizer.Draw(*this);
}

// The Wii build also takes commands 0x1D and 0x1E.
void InteractorModule::SimInteractor::OnCommandUpdate(InteractorInputManager::InteractorCommand command, float value)
{
    if (command == 7)
        mAxis[0].x = value;
    else if (command == 8)
        mAxis[0].y = value;
    else if (command == 15)
        mAxis[1].x = value;
    else if (command == 16)
        mAxis[1].y = value;
}

// Wii: Interactor::ResetInputState, then the bytes at 0x31 and 0x16C. PS2 inlines the base.
void InteractorModule::SimInteractor::ResetInputState()
{
    mAxis[0] = mAxis[1] = EVec2(0.0f);
    field_0x48 = 1;
    field_0x44 = 1;
    field_0x30 = 0;
    field_0x194 = 0;
}

void InteractorModule::SimInteractor::ResetSnapTimer()
{
    mSnapTimer = ESimsCam::s_newControlParms.mSnapTime;
    mSnapped = 0;
}

// The interaction goes to the Sim it belongs to.
int InteractorModule::SimInteractor::ChooseAction(Interaction *action)
{
    if (action == 0 || action->GetPerson() == 0)
        return 0;
    return ((cXPerson *)action->GetPerson())->AddAction(action);
}
