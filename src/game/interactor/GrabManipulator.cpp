#include "game/interactor/GrabManipulator.h"
#include "game/interactor/CreateObject.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/BlueprintInteractor.h"
#include "common/EGlobal.h"
#include "game/EHouse.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/ui/targets/s2c/G2DTarget.h"
#include "game/simulator/core/cXObject.h"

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
                field_0x1dc = 0;
                field_0x1e0 = 0;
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
                field_0x1dc = 0;
                field_0x1e0 = 0;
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
// size as a local, a Set() member, a pointer for each case, and the fields' own addresses.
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

// Wii: ISimInstance, what the cursor highlights. GetXOb gives the simulator's object.
class ISimInstance {
public:
    u8 pad_0x0[0x390];
    cXObject *mXOb; // 0x390

    cXObject *GetXOb() { return mXOb; }
};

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
    TNodeList<IBaseSimInstance *> objects(true);
    objects.RemoveAll();
    _globals.mHouse->mObjects->GetObjectsWithCursorHighlight(1, objects);
    if (objects.Head() && objects.Head() == objects.Tail()) {
        TryGrabbingWorldObjectFromId(((ISimInstance *)objects.Head()->mValue)->GetXOb()->GetID());
    } else if (objects.Head()) {
        ResetInputState();
        if (mParams.field_0x1c) {
            int count = 0;
            cXObject *found = 0;
            for (NLIteratorPtrType *node = objects.Head(); node; node = node->mNext) {
                ISimInstance *instance = (ISimInstance *)node->mValue;
                if (is_object_cloneable(instance ? instance->GetXOb() : 0)) {
                    found = instance->GetXOb();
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
