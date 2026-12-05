#include "game/interactor/PlaceManipulator.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"

// Wii: ObjectManipulator::OnCreate (inlined on PS2), then the input session's name.
void InteractorModule::PlaceManipulator::OnCreate()
{
    InteractorManager::GetVisualizer()->CreateResources(*this);
    mSessionName = "Interactor-Placemode";
}
