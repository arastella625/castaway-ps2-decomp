#include "game/interactor/GrabManipulator.h"
#include "game/interactor/CreateObject.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/BlueprintInteractor.h"
#include "common/EGlobal.h"
#include "game/EHouse.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/ISimInstance.h"
#include "game/interactor/CameraManager.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/ui/targets/s2c/G2DTarget.h"
#include "game/simulator/core/cXObject.h"
#include "game/ISimInstance.h"
#include "game/interactor/ObjectManipulatorInline.h"

// Inline for the constructor below; the copy is in ManipulatorSetup.cpp.
inline InteractorModule::GrabManipulator::GrabManipulatorParams::GrabManipulatorParams()
    : field_0x1c(0), mHasPos(0), mPos(0.0f)
{
    field_0x0 = 3;
}

InteractorModule::GrabManipulator::GrabManipulator()
{
    mInterestFade = 2;
}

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
// 0 picks up or drops; 1 throws away (or cancels a new object); 4 cancels, or acts as 0x18
// when nothing is held; 2 toggles blueprint mode; 5 and 6 turn the held object, or undo with
// the other turn button held; 9 to 12 nudge the cursor; 0x17 and 0x18 tell the client the
// tool is leaving (0x18 only with empty hands, clearing the undo command); 0x19 undoes; 0x1B
// grabs when the params allow it.
void InteractorModule::GrabManipulator::OnCommandPressed(InteractorInputManager::InteractorCommand command, float value)
{
    switch (command) {
    case 0:
        if (_globals.mG2D->IsG2DSpawned())
            break;
        if (mPlacement.mObject) {
            mMoved = 1;
            DropCurrentObject();
        } else {
            mParams.field_0x1c = 0;
            mMoved = 1;
            TryGrabbingWorldObject();
        }
        break;
    case 1:
        if (mLastPressFrame == _framecount)
            break;
        mLastPressFrame = _framecount;
        if (!mPlacement.mObject)
            break;
        if (mParams.field_0x1c) {
            mMoved = 1;
            UISimulatorSupport::play_sound(0x2AAFF358);
            CancelCurrentGrab();
        } else {
            mMoved = 1;
            TryRemoveCurrentObjectFromWorld();
        }
        break;
    case 2:
        BlueprintInteractor::m_blueprintMode ^= 1;
        UISimulatorSupport::play_sound(0x427A1515);
        break;
    case 9:
        if (AllowCursorNavigate()) {
            mMoved = 1;
            mAxis[0].y = 20.0f;
        }
        break;
    case 10:
        if (AllowCursorNavigate()) {
            mMoved = 1;
            mAxis[0].y = -20.0f;
        }
        break;
    case 11:
        if (AllowCursorNavigate()) {
            mMoved = 1;
            mAxis[0].x = -20.0f;
        }
        break;
    case 12:
        if (AllowCursorNavigate()) {
            mMoved = 1;
            mAxis[0].x = 20.0f;
        }
        break;
    case 4:
        if (mLastPressFrame == _framecount)
            break;
        mLastPressFrame = _framecount;
        if (mPlacement.mObject) {
            UISimulatorSupport::play_sound(0x2AAFF358);
            CancelCurrentGrab();
        } else {
            OnCommandPressed((InteractorInputManager::InteractorCommand)0x18, 0.0f);
        }
        break;
    case 0x1b:
        if (mParams.field_0x18 || mPlacement.mObject)
            break;
        mParams.field_0x1c = 1;
        TryGrabbingWorldObject();
        break;
    case 5:
        if (IsCmdDown(0x19)) {
            OnUndoButton();
        } else {
            PlacementObject *placement = &mPlacement;
            if (placement->mObject) {
                UISimulatorSupport::play_sound(0x735AADB9);
                placement->Rotate(1);
                mLastTile.mX = 0;
                mLastTile.mY = 0;
            }
        }
        break;
    case 0x19:
        OnUndoButton();
        break;
    case 6:
        if (IsCmdDown(0x18)) {
            OnUndoButton();
        } else {
            PlacementObject *placement = &mPlacement;
            if (placement->mObject) {
                UISimulatorSupport::play_sound(0x735AADB9);
                placement->Rotate(0);
                mLastTile.mX = 0;
                mLastTile.mY = 0;
            }
        }
        break;
    case 0x17: {
        CallbackData data(mParams.field_0x1c);
        NotifyClient(7, data, mParams);
        break;
    }
    case 0x18:
        if (mPlacement.mObject) {
            UISimulatorSupport::play_sound(0x6E2778B7);
        } else {
            m_UndoRedoCommand.EraseInline();
            CallbackData data(mParams.field_0x1c);
            NotifyClient(8, data, mParams);
        }
        break;
    }
}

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

int InteractorModule::GrabManipulator::CanPickupObject(cXObject *object)
{
    cXObject *lead = GetLeadObjectImpl(object);
    if (!lead || !lead->UserCanPickup())
        return 0;
    return 1;
}

#ifdef NON_MATCHING
// 42 of the 93 words here have no partner in the game's when the two are aligned: the game builds
// the low half of m_UndoRedoCommand's address again in each case, this keeps the whole address
// in a saved register and needs a larger frame. Tried: EraseInline, the memset written out, its
// size as a local, a Set() member, a pointer for each case, the fields' own addresses, and memset
// with a variable 0, through a pointer and through two inlines.
// Takes the carried object out of the world for good, with a command to undo it.
void InteractorModule::GrabManipulator::DestroyObjectInHand(eDestroyObjectContext context)
{
    cXObject *object = mPlacement.mObject;
    int size = sizeof(UndoRedoCommand);
    memset(&m_UndoRedoCommand, 0, size);
    if (object) {
        u32 guid = 0;
        ObjSelector *selector = object->GetSelector();
        if (selector)
            guid = selector->GetGUID();
        switch (context) {
        case kDestroyNoUndo:
            break;
        case kDestroyPlain:
            m_UndoRedoCommand.mType = 0x65;
            m_UndoRedoCommand.mGUID = guid;
            m_UndoRedoCommand.mDirection = object->GetData(1);
            m_UndoRedoCommand.mTile = mPlacement.mStartTile;
            break;
        case kDestroyForFunds:
            m_UndoRedoCommand.mType = 0x67;
            m_UndoRedoCommand.mGUID = guid;
            m_UndoRedoCommand.mDirection = object->GetData(1);
            m_UndoRedoCommand.mTile = mPlacement.mStartTile;
            m_UndoRedoCommand.mFunds = UISimulatorSupport::GetObjectValue(object);
            break;
        case kDestroyThird:
            m_UndoRedoCommand.mType = 0x6a;
            m_UndoRedoCommand.mGUID = guid;
            m_UndoRedoCommand.mDirection = object->GetData(1);
            m_UndoRedoCommand.mTile = mPlacement.mStartTile;
            break;
        }
    }
    UISimulatorSupport::NotifyInventoryOfObjectDeletion(object);
    mPlacement.Destroy();
    int enabled = 1;
    SetBaseCursorState(3);
    mTrackOverlap = enabled;
    mParams.field_0x1c = 0;
}
#endif

// Wii: is_object_cloneable: bit 5 of the object's data 0x2B forbids it.
static inline int is_object_cloneable(cXObject *object)
{
    if (!object)
        return 0;
    return !(((u16)object->GetData(0x2b) >> 5) & 1);
}

// One object under the cursor is picked up; of several, the player chooses from a menu.
void InteractorModule::GrabManipulator::TryGrabbingWorldObject()
{
    TNodeList<ISimInstance *> objects(true);
    objects.RemoveAll();
    _globals.mHouse->mObjects->GetObjectsWithCursorHighlight(1, objects);
    if (objects.Head() && objects.Head() == objects.Tail()) {
        TryGrabbingWorldObjectFromId(objects.GetValue(objects.Head())->mObject->GetID());
    } else if (objects.Head()) {
        ResetInputState();
        if (mParams.field_0x1c) {
            int count = 0;
            cXObject *found = 0;
            for (NLIteratorPtrType *node = objects.Head(); node; node = node->mNext) {
                ISimInstance *instance = objects.GetValue(node);
                if (is_object_cloneable(instance ? instance->mObject : 0)) {
                    found = instance->mObject;
                    count++;
                }
            }
            switch (count) {
            case 0:
                UISimulatorSupport::play_sound(0x6E2778B7);
                return;
            case 1:
                if (found)
                    TryGrabbingWorldObjectFromId(found->GetID());
                return;
            }
        }
        UISimulatorSupport::CreateGrabObjectMenu(objects);
    }
}

// Puts the carried object down, with a command to undo it: 0x68 for a new one, 0x64 for one
// that was moved. Where it can't stand, it goes back with its slot data.
// BUG: the object is read before the test for null.
void InteractorModule::GrabManipulator::DropCurrentObject()
{
    cXObject *object = mPlacement.GetObjectInHandInline();
    FTilePt tile = object->GetLocationRef();
    PlacementData data;
    if (object) {
        if (mPlacement.Drop(&data)) {
            m_UndoRedoCommand.EraseInline();
            if (mParams.field_0x1c) {
                m_UndoRedoCommand.mType = 0x68;
                m_UndoRedoCommand.mObjectID = object->GetID();
                m_UndoRedoCommand.mDirection = object->GetData(1);
                m_UndoRedoCommand.mTile = object->GetLocationRef();
                m_UndoRedoCommand.mFunds = UISimulatorSupport::get_price(object->GetSelector());
            } else {
                m_UndoRedoCommand.mType = 0x64;
                m_UndoRedoCommand.mObjectID = object->GetID();
                m_UndoRedoCommand.mDirection = mPlacement.GetOriginalDir();
                m_UndoRedoCommand.mTile = mPlacement.mStartTile;
            }
            CallbackData callback(mParams.field_0x1c, object);
            NotifyClient(0, callback, mParams);
            mGrabOffset.Set(0.0f);
            SetBaseCursorState(2);
            mTrackOverlap = 1;
            if (mParams.mFireMarshall)
                mParams.mFireMarshall->UpdateFireCode();
            mParams.field_0x1c = 0;
        } else {
            mPlacement.Place(tile, data);
        }
    }
}

// Picks an object up, or with field_0x1c set buys another like it. The point of the object under
// the cursor, halfway between where the cursor's ray enters it and where it leaves, sets the grab
// offset; a ray that misses sets none.
void InteractorModule::GrabManipulator::TryGrabbingWorldObjectFromId(s16 id)
{
    cXObject *object = GetObjectModule()->GetObjectFromID(id);
    if (object) {
        cXMTObject *whole = object->GetMTObject();
        if (whole)
            object = whole->GetFirstMultiTileObject();
        field_0x1e8 = 1;
        EVec3 pos(object->GetLocationRef().mY * 0.0625f, object->GetLocationRef().mX * 0.0625f, 0.0f);
        if (!field_0x1d0) {
            mReturning = 1;
            mReturnFrames = 3;
            CameraManager::GetSingleton()->GetCamera()->SetTarget(pos);
        } else {
            EVec2 arrow = GetArrowPos();
            EVec3 direction;
            _globals.TransformToWorld(arrow, direction);
            CameraWindow *window = (CameraWindow *)_globals.GetWin();
            if (!window)
                return;
            EVec3 from = window->mCameraPos;
            ISimInstance *instance = (ISimInstance *)object->GetISimInstance();
            EVec3 back;
            EVec3 front;
            f32 distance = 3.40282347e+38f;
            bool missed = false;
            if (SimInstanceHitAABB(-direction, from + direction * 1000.0f, instance, back, distance) != 1)
                missed = true;
            if (!SimInstanceHitAABB(direction, from, instance, front, distance))
                missed = true;
            if (!missed) {
                EVec3 middle = (back + front) * 0.5f;
                UpdateFloorOffset(middle.z);
                EVec3 offset = pos - middle;
                UpdateObjectGrabOffset(offset);
            } else {
                UpdateObjectGrabOffset(EVec3(0.0f));
                UpdateFloorOffset(0.0f);
            }
        }
    }
    if (mParams.field_0x1c) {
        if (!is_object_cloneable(object)) {
            UISimulatorSupport::play_sound(0x6E2778B7);
            return;
        }
        if (!object)
            return;
        cXObject *lead = GetLeadObjectImpl(object);
        if (!lead)
            return;
        ObjSelector *selector = lead->GetSelector();
        if (!selector)
            return;
        selector = selector->GetMasterSelector();
        if (!selector)
            return;
        int price = UISimulatorSupport::get_price(selector);
        int funds = GetSimulatorFunds();
        if (!_globals.mEnableFreeItems && price > funds) {
            UISimulatorSupport::play_sound(0x6E2778B7);
            return;
        }
        if (mParams.mFireMarshall && !mParams.mFireMarshall->AllowPlacement()) {
            UISimulatorSupport::play_sound(0x6E2778B7);
            return;
        }
        if (mPlacement.CreateNewPlacementObjectFromGuid(selector->GetGUID(), 0)) {
            cXObject *copy = mPlacement.GetObjectInHandInline();
            if (copy) {
                copy->SetWasPlacedByPlayer(true);
                int direction = lead->GetData(1);
                for (u32 i = 0; i < 4; i++) {
                    if (copy->GetData(1) == direction)
                        break;
                    mPlacement.Rotate(0);
                }
                mMoved = 1;
            }
            UISimulatorSupport::play_sound(0x89B47036);
            mTrackOverlap = 0;
            CallbackData data(mParams.field_0x1c, copy);
            NotifyClient(3, data, mParams);
            SetBaseCursorState(5);
        } else {
            UISimulatorSupport::play_sound(0x6E2778B7);
        }
    } else {
        if (mPlacement.GrabExistingObjectInstanceFromId(id)) {
            mTrackOverlap = 0;
            UISimulatorSupport::play_sound(0x66DEDE72);
            CallbackData data(mParams.field_0x1c);
            data.mObject = mPlacement.GetObjectInHandInline();
            NotifyClient(3, data, mParams);
            SetBaseCursorState(3);
            mMoved = 1;
        } else {
            UISimulatorSupport::play_sound(0x6E2778B7);
        }
    }
    mLastTile.mX = 0;
    mLastTile.mY = 0;
}

// Undoes the last command and leaves the one that redoes it. Not with an object in hand.
bool InteractorModule::GrabManipulator::OnUndoButton()
{
    if (mPlacement.GetObjectInHandInline())
        return false;
    if (!m_UndoRedoCommand.mType)
        return false;
    cXObject *object;
    ObjSelector *selector;
    InventoryItems *items;
    PlacementData data;
    PlacementObject placement;
    UndoRedoCommand command = m_UndoRedoCommand;
    m_UndoRedoCommand.EraseInline();
    switch (command.mType) {
    case 0x64:
        object = GetObjectModule()->GetObjectFromID(command.mObjectID);
        if (CanPickupObject(object)) {
            if (object) {
                m_UndoRedoCommand.mType = 0x64;
                m_UndoRedoCommand.mObjectID = object->GetID();
                m_UndoRedoCommand.mDirection = object->GetData(1);
                m_UndoRedoCommand.mTile = object->GetLocationRef();
            }
            placement.GrabExistingObjectInstanceFromId(command.mObjectID);
            mMoved = 1;
            placement.SetDirection(command.mDirection);
            placement.Place(command.mTile, data);
            placement.Drop(0);
        }
        break;
    case 0x65:
        m_UndoRedoCommand.mType = 0x66;
        m_UndoRedoCommand.mObjectID = 0;
        m_UndoRedoCommand.mDirection = command.mDirection;
        m_UndoRedoCommand.mTile = command.mTile;
        placement.CreateNewPlacementObjectFromGuid(command.mGUID, 0);
        mMoved = 1;
        placement.SetDirection(command.mDirection);
        placement.Place(command.mTile, data);
        object = placement.GetObjectInHandInline();
        if (object)
            m_UndoRedoCommand.mObjectID = object->GetID();
        placement.Drop(0);
        break;
    case 0x66:
        object = GetObjectModule()->GetObjectFromID(command.mObjectID);
        if (CanPickupObject(object)) {
            if (object) {
                m_UndoRedoCommand.mType = 0x65;
                selector = object->GetSelector();
                m_UndoRedoCommand.mGUID = selector ? selector->GetGUID() : 0;
                m_UndoRedoCommand.mDirection = object->GetData(1);
                m_UndoRedoCommand.mTile = object->GetLocationRef();
            }
            placement.GrabExistingObjectInstanceFromId(command.mObjectID);
            placement.Destroy();
        }
        break;
    case 0x67:
        m_UndoRedoCommand.mType = 0x68;
        m_UndoRedoCommand.mObjectID = 0;
        m_UndoRedoCommand.mDirection = command.mDirection;
        m_UndoRedoCommand.mTile = command.mTile;
        m_UndoRedoCommand.mFunds = command.mFunds;
        placement.CreateNewPlacementObjectFromGuid(command.mGUID, 0);
        mMoved = 1;
        placement.SetDirection(command.mDirection);
        placement.Place(command.mTile, data);
        object = placement.GetObjectInHandInline();
        if (object) {
            m_UndoRedoCommand.mObjectID = object->GetID();
            object->SetWasPlacedByPlayer(true);
            object->SetData(0x29, command.mFunds);
        }
        placement.Drop(0);
        SetSimulatorFunds(GetSimulatorFunds() - command.mFunds);
        UISimulatorSupport::play_sound(0x80E1A9CD);
        break;
    case 0x68:
        object = GetObjectModule()->GetObjectFromID(command.mObjectID);
        if (CanPickupObject(object)) {
            if (object) {
                selector = object->GetSelector();
                m_UndoRedoCommand.mType = 0x67;
                m_UndoRedoCommand.mGUID = selector ? selector->GetGUID() : 0;
                m_UndoRedoCommand.mDirection = command.mDirection;
                m_UndoRedoCommand.mTile = command.mTile;
                m_UndoRedoCommand.mFunds = command.mFunds;
            }
            placement.GrabExistingObjectInstanceFromId(command.mObjectID);
            placement.Destroy();
            SetSimulatorFunds(GetSimulatorFunds() + command.mFunds);
            UISimulatorSupport::play_sound(0x590D3A50);
        }
        break;
    case 0x6a:
        m_UndoRedoCommand.mType = 0x69;
        m_UndoRedoCommand.mObjectID = 0;
        m_UndoRedoCommand.mDirection = command.mDirection;
        m_UndoRedoCommand.mTile = command.mTile;
        placement.CreateNewPlacementObjectFromGuid(command.mGUID, 0);
        mMoved = 1;
        placement.SetDirection(command.mDirection);
        placement.Place(command.mTile, data);
        object = placement.GetObjectInHandInline();
        if (object) {
            m_UndoRedoCommand.mObjectID = object->GetID();
            object->SetWasPlacedByPlayer(true);
        }
        placement.Drop(0);
        items = UISimulatorSupport::GetInventoryFromCurrentFamily();
        if (items)
            items->RemoveObjectItemOutOfLine(command.mGUID);
        break;
    case 0x69:
        object = GetObjectModule()->GetObjectFromID(command.mObjectID);
        if (CanPickupObject(object)) {
            if (object) {
                selector = object->GetSelector();
                m_UndoRedoCommand.mType = 0x6a;
                m_UndoRedoCommand.mGUID = selector ? selector->GetGUID() : 0;
                m_UndoRedoCommand.mDirection = command.mDirection;
                m_UndoRedoCommand.mTile = command.mTile;
            }
            items = UISimulatorSupport::GetInventoryFromCurrentFamily();
            if (items)
                items->AddObjectItem(object);
            placement.GrabExistingObjectInstanceFromId(command.mObjectID);
            placement.Destroy();
        }
        break;
    default:
        return false;
    }
    UISimulatorSupport::play_sound(0x2AAFF358);
    CallbackData callback(mParams.field_0x1c);
    NotifyClient(10, callback, mParams);
    return true;
}
