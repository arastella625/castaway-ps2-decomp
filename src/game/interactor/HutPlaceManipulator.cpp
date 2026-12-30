#include "game/interactor/HutPlaceManipulator.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/interactor/CameraManager.h"
#include "game/GameData.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/ISimInstance.h"

// Wii: ObjectManipulator::OnCreate (inlined on PS2), then the input session's name.
void InteractorModule::HutPlaceManipulator::OnCreate()
{
    InteractorManager::GetVisualizer()->CreateResources(*this);
    mSessionName = "Interactor-HutPlacemode";
}

// PlaceManipulator::OnStart's shape, with mMoved set and no cursor reference.
void InteractorModule::HutPlaceManipulator::OnStart(const InteractorParams *params)
{
    ObjectManipulator::OnStart(params);
    mMoved = 1;
    if (!BlueprintInteractor::m_blueprintMode) {
        RayManipulator::Update(0.1f);
        ESimsCam *camera = _gd.GetPlayerCamera();
        if (camera)
            mPos = *camera->GetTarget();
        ClampPosToWorld(mPos);
    }
    SetBaseCursorState(3);
    StartPlacement((const HutPlaceManipulatorParams *)params);
}

// In blueprint mode the direction commands move the hut twenty units a repeat; unlike the
// grab and place tools, this one does not set mMoved.
void InteractorModule::HutPlaceManipulator::OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value)
{
    switch (command) {
    case 9:
        if (BlueprintInteractor::m_blueprintMode) {
            mAxis[0].y = 20.0f;
        }
        break;
    case 10:
        if (BlueprintInteractor::m_blueprintMode) {
            mAxis[0].y = -20.0f;
        }
        break;
    case 11:
        if (BlueprintInteractor::m_blueprintMode) {
            mAxis[0].x = -20.0f;
        }
        break;
    case 12:
        if (BlueprintInteractor::m_blueprintMode) {
            mAxis[0].x = 20.0f;
        }
        break;
    }
}

// The accept command places the object, the two rotate commands turn it a quarter, and the
// last two (which only the HUD sends, by their code) tell the client to stop or to undo.
void InteractorModule::HutPlaceManipulator::OnCommandPressed(InteractorInputManager::InteractorCommand command, float value)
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
            mAxis[0].y = 20.0f;
        }
        break;
    case 10:
        if (BlueprintInteractor::m_blueprintMode) {
            mAxis[0].y = -20.0f;
        }
        break;
    case 11:
        if (BlueprintInteractor::m_blueprintMode) {
            mAxis[0].x = -20.0f;
        }
        break;
    case 12:
        if (BlueprintInteractor::m_blueprintMode) {
            mAxis[0].x = 20.0f;
        }
        break;
    case 4:
        if (mPlacement.mObject)
            CancelSession();
        break;
    case 5:
        mMoved = 1;
        UISimulatorSupport::play_sound(0x735AADB9);
        mPlacement.Rotate(1);
        field_0x1dc = 0;
        field_0x1e0 = 0;
        break;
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

// cXObject::IsWindow, as in PlaceManipulator.cpp.
static inline bool IsWindow(cXObject *object)
{
    bool window = false;
    if (object->GetTypeOutOfLine() == 8 && (s16)object->GetSelector()->GetFnTable()->HasFunction(kObjEntryPortal) == 0)
        window = true;
    return window;
}

// PlaceManipulator::CancelSession, and the hut's placement object and recipe go too.
void InteractorModule::HutPlaceManipulator::CancelSession()
{
    CallbackData data;
    NotifyClient(4, data, *(InteractorParams *)mParams);
    cXObject *object = mPlacement.GetObjectInHandInline();
    if (object) {
        bool lights = false;
        if (object->GetData(0x10) == 1 || IsWindow(object))
            lights = true;
        EVec2 arrow(0.0f);
        if (object->GetISimInstance())
            arrow = CalculateArrowPos(object->GetISimInstance()->GetObCenter());
        SetNewArrowPosition(arrow);
        CURTarget::Instance()->AddVisibilityRef(field_0x64, "HutPlaceManipulator::CancelSession");
    }
    mPlacement.Destroy();
    if (mHutIO)
        mHutIO->DeleteHutPlacementObject();
    if (mRecipe)
        delete mRecipe;
    mRecipe = 0;
    mTrackOverlap = 1;
    if (BlueprintInteractor::m_blueprintMode)
        ExitBlueprintMode();
}
