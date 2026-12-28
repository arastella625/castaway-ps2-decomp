#include "game/interactor/ObjectManipulator.h"
#include "game/interactor/InteractorManager.h"
#include "game/ui/core/CURTarget.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/ISimInstance.h"
#include "common/EGlobal.h"

// Leaves blueprint mode if this tool entered it, then clears the camera filter, ends the input
// session and drops the cursor reference.
void InteractorModule::ObjectManipulator::OnStop()
{
    if (BlueprintInteractor::m_blueprintMode) {
        SetBlueprintModeInteractorChanging();
        if (field_0x1e4)
            ExitBlueprintMode();
    }
    ClearCameraFilterInline(mPlayer);
    InteractorManager::GetInputManager()->CloseSession(mPlayer);
    if (field_0x64)
        CURTarget::Instance()->DelVisibilityRef(field_0x64, "ObjectManipulator::OnStop");
}

// Destroys the placement object, then RayManipulator's part.
InteractorModule::ObjectManipulator::~ObjectManipulator()
{
}

// Wii: visualizer.PreDraw(*this), inlined on PS2: the first draw entry of this interactor's
// resource set gets the player and goes into the house's draw table.
void InteractorModule::ObjectManipulator::PreDraw(InteractorVisualizer &visualizer)
{
    EOrderTableData *data = visualizer.GetInteractorResourceSet(this)->GetOrderTableData(0);
    data->mPlayer = GetPlayerId();
    _globals.mHouse->InsertHouseObject(data);
}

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

// Keeps the centre of the nearest object the cursor overlaps, on top of its box. Null starts
// a new search from the cursor.
extern const f32 kObjectOverlapFar; // 0x4B01AC
void InteractorModule::ObjectManipulator::UpdateOverlapIntersection(OverlapData *data)
{
    if (mTrackOverlap) {
        if (data) {
            EVec3 center = data->mBound->Center();
            center.z = data->mBound->mMax.z;
            EVec3 diff(center.x - mPos.x, center.y - mPos.y, 0.0f);
            f32 distSq = diff.x * diff.x + diff.y * diff.y;
            if (distSq < mOverlapDistSq) {
                mOverlapPos = center;
                mOverlapDistSq = distSq;
            }
        } else {
            mOverlapPos = mPos;
            mOverlapPos.z = 0.0f;
            mOverlapDistSq = kObjectOverlapFar;
        }
    }
}

InteractorModule::PlacementObject::PlacementObject()
{
    mObject = 0;
    mGridObject = 0;
    field_0x14 = 0;
}

InteractorModule::PlacementObject *InteractorModule::ObjectManipulator::GetPlacementObject()
{
    return &mPlacement;
}

// Puts the cursor back where the object was grabbed.
int InteractorModule::ObjectManipulator::ResetGrab()
{
    int reset;
    if (mPlacement.mObject) {
        EVec3 pos = mPos - mGrabOffset;
        SetNewArrowPosition(CalculateArrowPos(pos));
        reset = 1;
    } else {
        reset = 0;
    }
    return reset;
}

// Puts the cursor on the carried object and keeps the distance between the object's tile and
// its drawn centre as the grab offset.
int InteractorModule::ObjectManipulator::GradualCenterToObject()
{
    cXObject *object = mPlacement.mObject;
    int centered;
    if (object) {
        EVec3 center = object->GetISimInstance()->GetObCenter();
        center.z = 0.0f;
        f32 height;
        {
            EVec3 pos(object->GetLocationRef().mY * 0.0625f, object->GetLocationRef().mX * 0.0625f, 0.0f);
            EVec3 offset;
            offset.z = height = center.z;
            offset.x = pos.x - center.x;
            offset.y = pos.y - center.y;
            UpdateObjectGrabOffset(offset);
        }
        mPos = center;
        mCamera->SetTarget(mPos);
        SetNewArrowPosition(CalculateArrowPos(mPos));
        mPos += mGrabOffset;
        SetArrowHeight(height);
        centered = 1;
    } else {
        centered = 0;
    }
    return centered;
}
