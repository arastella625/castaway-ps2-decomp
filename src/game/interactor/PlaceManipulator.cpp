#include "game/interactor/PlaceManipulator.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/interactor/CameraManager.h"
#include "game/ui/core/CURTarget.h"
#include "game/GameData.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/ISimInstance.h"
#include "game/interactor/ObjectManipulatorInline.h"

// Inline for the constructor below; the copy is in ManipulatorSetup.cpp.
inline InteractorModule::PlaceManipulator::PlaceManipulatorParams::PlaceManipulatorParams()
    : mGUID(0), field_0x20(0), field_0x24(0), field_0x28(0), mCanCancel(1)
{
    field_0x0 = 7;
}

InteractorModule::PlaceManipulator::PlaceManipulator()
{
    mInterestFade = 2;
}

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
        if (mPlacement.mObject && mParams.mCanCancel)
            CancelSession();
        break;
    case 5:
        mMoved = 1;
        UISimulatorSupport::play_sound(0x735AADB9);
        mPlacement.Rotate(1);
        mLastTile.mX = 0;
        mLastTile.mY = 0;
        break;
    case 3:
    case 6:
        mMoved = 1;
        UISimulatorSupport::play_sound(0x735AADB9);
        mPlacement.Rotate(0);
        mLastTile.mX = 0;
        mLastTile.mY = 0;
        break;
    case 23: {
        CallbackData data;
        NotifyClient(7, data, mParams);
        break;
    }
    case 24:
        if (mPlacement.mObject) {
            UISimulatorSupport::play_sound(0x6E2778B7);
        } else {
            m_UndoRedoCommand.EraseInline();
            CallbackData data;
            NotifyClient(8, data, mParams);
        }
        break;
    }
}

// cXObject::IsWindow, whose inline is in cXObject.cpp.
static inline bool IsWindow(cXObject *object)
{
    bool window = false;
    if (object->GetTypeOutOfLine() == 8 && (s16)object->GetSelector()->GetFnTable()->HasFunction(kObjEntryPortal) == 0)
        window = true;
    return window;
}

// Gives the object up. The cursor goes back to where the object was on the screen.
// The lighting the Wii recomputes for a lamp or a window isn't here, but the two tests are.
void InteractorModule::PlaceManipulator::CancelSession()
{
    CallbackData data;
    NotifyClient(4, data, mParams);
    cXObject *object = mPlacement.GetObjectInHandInline();
    if (object) {
        bool lights = false;
        if (object->GetData(0x10) == 1 || IsWindow(object))
            lights = true;
        EVec2 arrow(0.0f);
        if (object->GetISimInstance())
            arrow = CalculateArrowPos(object->GetISimInstance()->GetObCenter());
        SetNewArrowPosition(arrow);
        if (field_0x64)
            CURTarget::Instance()->AddVisibilityRef(field_0x64, "PlaceManipulator::CancelSession");
    }
    mPlacement.Destroy();
    mTrackOverlap = 1;
    if (BlueprintInteractor::m_blueprintMode)
        ExitBlueprintMode();
}

// Creates the object to place, turned the way the params ask, and puts it in hand.
inline void InteractorModule::PlaceManipulator::StartPlacementInline(const PlaceManipulatorParams *params)
{
    if (params) {
        mParams = *params;
        if (mPlacement.CreateNewPlacementObjectFromGuid(mParams.mGUID, mParams.field_0x20)) {
            if (mParams.field_0x24) {
                cXObject *object = mPlacement.GetObjectInHandInline();
                if (object) {
                    for (u32 i = 0; i < 4; i++) {
                        if (object->GetData(1) == mParams.field_0x28)
                            break;
                        mPlacement.Rotate(0);
                    }
                }
            }
            mTrackOverlap = 0;
            mMoved = 1;
        }
    }
}

void InteractorModule::PlaceManipulator::StartPlacement(const PlaceManipulatorParams *params)
{
    StartPlacementInline(params);
}

// Puts the object down, with a command to undo it: 0x69 for one from the inventory, 0x68 for a new
// one. The client may ask for another like it, which starts the way this one faced.
void InteractorModule::PlaceManipulator::TryPlacingCurrentObject()
{
    m_UndoRedoCommand.EraseInline();
    cXObject *object = mPlacement.GetObjectInHandInline();
    if (object) {
        FTilePt tile = object->GetLocationRef();
        PlacementData data;
        int direction = object->GetData(1);
        if (mPlacement.Drop(&data) == 1) {
            if (mParams.field_0x18)
                m_UndoRedoCommand.mType = 0x69;
            else
                m_UndoRedoCommand.mType = 0x68;
            m_UndoRedoCommand.mObjectID = object->GetID();
            m_UndoRedoCommand.mDirection = direction;
            m_UndoRedoCommand.mTile = object->GetLocationRef();
            m_UndoRedoCommand.mFunds = UISimulatorSupport::get_price(object->GetSelector());
            if (object)
                object->SetWasPlacedByPlayer(true);
            CallbackData callback;
            callback.field_0x10 = mParams.mGUID;
            callback.field_0x14 = (int)object;
            NotifyClient(0, callback, mParams);
            if (callback.field_0xc) {
                mParams.field_0x24 = 1;
                mParams.field_0x28 = direction;
                StartPlacementInline(&mParams);
            } else {
                mTrackOverlap = 1;
                SetNewArrowPosition(CalculateArrowPos(object->GetISimInstance()->GetObCenter()));
                if (field_0x64)
                    CURTarget::Instance()->AddVisibilityRef(field_0x64,
                                                            "PlaceManipulator::TryPlacingCurrentObject");
            }
        } else {
            mPlacement.Place(tile, data);
        }
    }
}
