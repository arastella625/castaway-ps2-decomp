#include "game/interactor/GrabManipulator.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"

// Wii: a tail call to ObjectManipulator::OnCreate, inlined on PS2.
void InteractorModule::GrabManipulator::OnCreate()
{
    InteractorManager::GetVisualizer()->CreateResources(*this);
}
