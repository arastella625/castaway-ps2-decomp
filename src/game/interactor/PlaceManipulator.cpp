#include "game/interactor/PlaceManipulator.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/interactor/CameraManager.h"
#include "game/ui/core/CURTarget.h"
#include "game/GameData.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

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

// The accept command places the object, the two rotate commands turn it a quarter, and the
// last two (which only the HUD sends, by their code) tell the client to stop or to undo.
void InteractorModule::PlaceManipulator::OnCommandPressed(InteractorInputManager::InteractorCommand command, float value)
{
    switch (command) {
    case 0:
        if (mPlacement.mObject)
            TryPlacingCurrentObject();
        break;
    case 2:
        BlueprintInteractor::m_blueprintMode ^= 1;
        break;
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
    case 4:
        if (mPlacement.mObject && field_0x21c)
            CancelSession();
        break;
    case 5:
        mMoved = 1;
        UISimulatorSupport::play_sound(0x735AADB9);
        mPlacement.Rotate(1);
        field_0x1dc = 0;
        field_0x1e0 = 0;
        break;
    case 3:
    case 6:
        mMoved = 1;
        UISimulatorSupport::play_sound(0x735AADB9);
        mPlacement.Rotate(0);
        field_0x1dc = 0;
        field_0x1e0 = 0;
        break;
    case 23: {
        CallbackData data;
        NotifyClient(7, data, *(InteractorParams *)mParams);
        break;
    }
    case 24:
        if (mPlacement.mObject) {
            UISimulatorSupport::play_sound(0x6E2778B7);
        } else {
            m_UndoRedoCommand.EraseInline();
            CallbackData data;
            NotifyClient(8, data, *(InteractorParams *)mParams);
        }
        break;
    }
}

InteractorModule::PlaceManipulator::PlaceManipulatorParams::PlaceManipulatorParams()
    : field_0x1c(0), field_0x20(0), field_0x24(0), field_0x28(0), mCanCancel(1)
{
    field_0x0 = 7;
}
