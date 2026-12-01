#include "game/interactor/ObjectManipulator.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"

// Wii: GetSingleton()->GetVisualizer()->CreateResources(*this).
void InteractorModule::ObjectManipulator::OnCreate()
{
    InteractorManager::GetVisualizer()->CreateResources(*this);
}

void InteractorModule::ObjectManipulator::OnDestroy()
{
    InteractorManager::GetVisualizer()->DestroyResourceSet(*this);
}

// The Wii build also takes commands 0x1D and 0x1E.
void InteractorModule::ObjectManipulator::OnCommandUpdate(InteractorInputManager::InteractorCommand command, float value)
{
    switch (command) {
    case 7:
        mAxis[0].x = value;
        mMoved = 1;
        break;
    case 8:
        mAxis[0].y = value;
        mMoved = 1;
        break;
    case 15:
        mAxis[1].x = value;
        break;
    case 16:
        mAxis[1].y = value;
        break;
    }
}

void InteractorModule::ObjectManipulator::OnCommandReleased(InteractorInputManager::InteractorCommand command)
{
    switch (command) {
    case 7:
        mAxis[0].x = 0.0f;
        break;
    case 8:
        mAxis[0].y = 0.0f;
        break;
    case 15:
        mAxis[1].x = 0.0f;
        break;
    case 16:
        mAxis[1].y = 0.0f;
        break;
    }
}

void InteractorModule::ObjectManipulator::Draw(InteractorVisualizer &visualizer)
{
    visualizer.Draw(*this);
}

// The grab offset keeps only x and y.
void InteractorModule::ObjectManipulator::UpdateObjectGrabOffset(const EVec3 &offset)
{
    mGrabOffset = offset;
    mGrabOffset.z = 0.0f;
}
