#include "game/interactor/PlaceManipulator.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/interactor/CameraManager.h"
#include "game/ui/core/CURTarget.h"
#include "game/GameData.h"

// Wii: ObjectManipulator::OnCreate (inlined on PS2), then the input session's name.
void InteractorModule::PlaceManipulator::OnCreate()
{
    InteractorManager::GetVisualizer()->CreateResources(*this);
    mSessionName = "Interactor-Placemode";
}

// Outside blueprint mode the cursor starts at the camera's target, clamped to the world.
// BUG: the cursor reference is dropped only when it is 0 (the Wii tests the same way).
void InteractorModule::PlaceManipulator::OnStart(const InteractorParams *params)
{
    ObjectManipulator::OnStart(params);
    if (!BlueprintInteractor::m_blueprintMode) {
        RayManipulator::Update(0.1f);
        ESimsCam *camera = _gd.GetPlayerCamera();
        if (camera)
            mPos = *camera->GetTarget();
        ClampPosToWorld(mPos);
    }
    if (!field_0x64)
        CURTarget::Instance()->DelVisibilityRef(field_0x64, "PlaceManipulator::OnStart");
    SetBaseCursorState(3);
    StartPlacement((const PlaceManipulatorParams *)params);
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
