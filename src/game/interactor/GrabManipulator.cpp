#include "game/interactor/GrabManipulator.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

// Wii: a tail call to ObjectManipulator::OnCreate, inlined on PS2.
void InteractorModule::GrabManipulator::OnCreate()
{
    InteractorManager::GetVisualizer()->CreateResources(*this);
}

// The params are copied whole: PS2's implicit assignment copies the 0x30 bytes and puts the
// vptr word back.
void InteractorModule::GrabManipulator::OnStart(const InteractorParams *params)
{
    mParams = *(const GrabManipulatorParams *)params;
    mSessionName = "GrabManipulator";
    ObjectManipulator::OnStart(params);
    SetBaseCursorState(2);
    if (mParams.mHasPos)
        mPos = mParams.mPos;
    mPlacement.Initialize();
}

// In blueprint mode the direction commands move the object twenty units a repeat.
void InteractorModule::GrabManipulator::OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value)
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

InteractorModule::GrabManipulator::GrabManipulatorParams::GrabManipulatorParams()
    : field_0x1c(0), mHasPos(0), mPos(0.0f)
{
    field_0x0 = 3;
}

void InteractorModule::GrabManipulator::CancelCurrentGrab()
{
    {
        CallbackData data(mParams.field_0x1c);
        NotifyClient(1, data, mParams);
        mGrabOffset.Set(0.0f);
        if (mParams.field_0x1c)
            mPlacement.Destroy();
        else
            mPlacement.Reset();
        SetBaseCursorState(2);
        mTrackOverlap = 1;
    }
    mParams.field_0x1c = 0;
}

void InteractorModule::GrabManipulator::TryRemoveCurrentObjectFromWorld()
{
    if (mPlacement.CanObjectBeDestroyed()) {
        ResetInputState();
        field_0x17c.y = 0.0f;
        field_0x17c.x = 0.0f;
        CallbackData data(mParams.field_0x1c, mPlacement.mObject);
        NotifyClient(2, data, mParams);
    } else {
        UISimulatorSupport::play_sound(0x6E2778B7);
    }
}

// Wii: GetLeadObjectImpl, a free function: the first part of an object of several tiles.
static inline cXObject *GetLeadObjectImpl(cXObject *object)
{
    if (object) {
        if (object->IsMultiTile()) {
            cXObject *lead = object->GetMTObject()->GetFirstMultiTileObject();
            if (lead)
                return lead;
            return object;
        }
        return object;
    }
    return 0;
}

int InteractorModule::GrabManipulator::CanPickupObject(cXObject *object)
{
    cXObject *lead = GetLeadObjectImpl(object);
    if (!lead || !lead->UserCanPickup())
        return 0;
    return 1;
}
