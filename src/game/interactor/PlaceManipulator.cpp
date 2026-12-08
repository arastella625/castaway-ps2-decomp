#include "game/interactor/PlaceManipulator.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/BlueprintInteractor.h"

// Wii: ObjectManipulator::OnCreate (inlined on PS2), then the input session's name.
void InteractorModule::PlaceManipulator::OnCreate()
{
    InteractorManager::GetVisualizer()->CreateResources(*this);
    mSessionName = "Interactor-Placemode";
}

// In blueprint mode the direction commands move the object twenty units a repeat.
void InteractorModule::PlaceManipulator::OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value)
{
    switch (command) {
    case 9:
        if (BlueprintInteractor::m_blueprintMode) {
            mMoved = 1;
            mAxis[0].y = 20.0f;
        }
        break;
    case 10:
        if (BlueprintInteractor::m_blueprintMode) {
            mMoved = 1;
            mAxis[0].y = -20.0f;
        }
        break;
    case 11:
        if (BlueprintInteractor::m_blueprintMode) {
            mMoved = 1;
            mAxis[0].x = -20.0f;
        }
        break;
    case 12:
        if (BlueprintInteractor::m_blueprintMode) {
            mMoved = 1;
            mAxis[0].x = 20.0f;
        }
        break;
    }
}
