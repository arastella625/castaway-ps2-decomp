#define CTILEPT_DECLARE_ONLY
#include "game/interactor/ObjectManipulator.h"
#include "game/interactor/InteractorManager.h"
#include "game/ui/core/CURTarget.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/ISimInstance.h"
#include "common/EGlobal.h"
#include "game/EHouse.h"
#include "game/GameData.h"
#include "game/ISimInstance.h"
#include "game/level/EBaseInstance.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

f32 CallFabsf(f32 x) __asm__("fabsf"); // so that it is a call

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

// Keeps the cursor where it was on the object.
int InteractorModule::ObjectManipulator::LockCursorToObject()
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
int InteractorModule::ObjectManipulator::ResetGrab()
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
        UpdateFloorOffset(height);
        centered = 1;
    } else {
        centered = 0;
    }
    return centered;
}

// Brings the camera and the cursor a step nearer to the carried object: a tenth of the grab offset
// and of the arrow's height go, and the camera's target moves a quarter of the way.
int InteractorModule::ObjectManipulator::GradualCenterToObject()
{
    cXObject *object = mPlacement.mObject;
    if (!object)
        return 0;
    EVec3 offset = mGrabOffset * 0.9f;
    UpdateObjectGrabOffset(offset);
    field_0x184 *= 0.9f;
    LockCursorToObject();
    EVec3 target = *mCamera->GetTarget();
    f32 height = InteractorVisualizer::s_gridDrawOffset[_globals.mHouse->mLot - 1];
    EVec3 center = object->GetISimInstance()->GetObCenter();
    center.z = height;
    mCamera->SetTarget(target * 0.75f + center * 0.25f);
    return 1;
}

#ifdef NON_MATCHING
// 6 of 210 words differ: the high halves of the stick table's address and of the controller's
// pointer have each other's registers, a1 and a3. Tried: the params as a typed pointer and a
// reference, the player, the name and the manager as locals, the two tables not const, the
// tables or the first three stores in other places, and the session's entry as a local.
// Thirteen buttons and both sticks. The params say whether to leave blueprint mode at the end.
void InteractorModule::ObjectManipulator::OnStart(const InteractorParams *params)
{
    mPlayer = params->mPlayer;
    field_0x1e4 = ((const ObjectManipulatorParams *)params)->field_0x18;
    mLastTile.Set(-1, -1);
    const InteractorInputManager::ButtonSemantic buttons[] = {
        {5, (InteractorInputManager::InteractorCommand)1},
        {0x37, (InteractorInputManager::InteractorCommand)1},
        {6, (InteractorInputManager::InteractorCommand)4},
        {0x12, (InteractorInputManager::InteractorCommand)0x19},
        {0x13, (InteractorInputManager::InteractorCommand)0x1b},
        {0x18, (InteractorInputManager::InteractorCommand)5},
        {0x19, (InteractorInputManager::InteractorCommand)6},
        {0xa, (InteractorInputManager::InteractorCommand)2},
        {0x1c, (InteractorInputManager::InteractorCommand)0x17},
        {0x2f, (InteractorInputManager::InteractorCommand)9},
        {0x30, (InteractorInputManager::InteractorCommand)0xa},
        {0x31, (InteractorInputManager::InteractorCommand)0xb},
        {0x32, (InteractorInputManager::InteractorCommand)0xc},
    };
    const InteractorInputManager::StickSemantic sticks[] = {
        {0, 0, (InteractorInputManager::InteractorCommand)7},
        {0, 1, (InteractorInputManager::InteractorCommand)8},
        {1, 0, (InteractorInputManager::InteractorCommand)0xf},
        {1, 1, (InteractorInputManager::InteractorCommand)0x10},
    };
    InteractorManager::GetInputManager()->OpenSessionInline(params->mPlayer, this, 13, buttons, 4, sticks,
                                                            mSessionName, 100);
    SetCameraFilterInline(mPlayer);
    mExtents.x = 1.0f;
    mExtents.y = 1.0f;
    if (!field_0x64)
        CURTarget::Instance()->AddVisibilityRef(field_0x64, "ObjectManipulator::OnStart");
    if (BlueprintInteractor::m_blueprintMode)
        CheckAndReapplyBlueprintMode();
    _gd.mHud->TryCreateTutorialDialog((UISimulatorSupport::TutorialGUIManager::TutorialUnlockIndex)0x22,
                                      "intro_buildbuy_title", "intro_buildbuy", true, true, 0);
}
#endif

// Moves the cursor, by the camera's ray or in blueprint mode by the stick, and the carried object
// after it, one tile at a time. The cursor is pushed back until the whole object is in the world.
void InteractorModule::ObjectManipulator::Update(float seconds)
{
    int moved = mMoved;
    cXObject *object = mPlacement.mObject;
    mMoved = 0;
    if (mReturning && object) {
        EVec2 arrow;
        EVec3 pos;
        FTilePt tile = mPlacement.GetOverrideLocation();
        pos = tile.ToWorldSpace3();
        arrow = CalculateArrowPos(pos);
        SetNewArrowPosition(arrow);
        mPos = pos;
        if (--mReturnFrames <= 0 && !mCamera->InterpolatingInLivemode())
            mReturning = 0;
    } else {
        if (BlueprintInteractor::m_blueprintMode != BlueprintInteractor::m_lastBlueprintMode) {
            if (_gd.mHudTarget)
                _gd.mHudTarget->CloseMenu(false);
            if (BlueprintInteractor::m_blueprintMode) {
                EnterBlueprintMode(false);
            } else {
                ExitBlueprintMode();
                ResetCursor();
                ResetGrab();
            }
            BlueprintInteractor::m_lastBlueprintMode = BlueprintInteractor::m_blueprintMode;
        }
        if (BlueprintInteractor::m_blueprintMode) {
            int oneTile = 0;
            Interactor::Update(seconds);
            if (CallFabsf(mAxis[0].x) == 20.0f) {
                mAxis[0].x *= 0.05f;
                oneTile = 1;
            }
            if (CallFabsf(mAxis[0].y) == 20.0f) {
                mAxis[0].y *= 0.05f;
                oneTile = 1;
            }
            if (oneTile)
                MoveCursorOneTileAlongCameraTargetVector(mPos, mAxis[0], mCamera, kSnapCenter);
            else
                MoveCursorAlongCameraTargetVector(mPos, mAxis[0], mCamera, mCamera->GetCursorSpeed());
            SetCameraRotationPoint(mPos);
            ClampPosToWorld(mPos);
            SnapPositionToTile(mPos, mSnapPos, kSnapCenter);
        } else {
            mCamera->SetMode((ESimsCam::CameraMode)2);
            ParseControls();
            if (object) {
                if (!field_0x48)
                    GradualCenterToObject();
                else if (field_0x44 == 1 && !field_0x1e8)
                    LockCursorToObject();
            }
            RayManipulator::Update(seconds);
            mPos += mGrabOffset;
            field_0x1e8 = 0;
        }
    }
    if (object) {
        if (object->IsMultiTile()) {
            cXObject *whole = object->GetMTObject();
            FTileRect rect;
            int width;
            int height;
            whole->GetNumTiles(width, height);
            int offsetX = whole->mDef[0xb] >> 8;
            int offsetY = whole->mDef[0xb] & 0xff;
            rect.SetWhole(-offsetX << 4, -offsetY << 4, (width - offsetX) << 4, (height - offsetY) << 4);
            FTilePt half;
            half.mX = -8;
            half.mY = -8;
            rect.Offset(half);
            rect.Rotate(whole->GetData(1));
            half.mX = 8;
            half.mY = 8;
            rect.Offset(half);
            int left = rect.mMinX >> 4;
            int maxX = rect.mMaxX >> 4;
            int minY = rect.mMinY >> 4;
            int maxY = rect.mMaxY >> 4;
            int minX = left + (int)mPos.y;
            maxX += (int)mPos.y;
            minY += (int)mPos.x;
            maxY += (int)mPos.x;
            if (minX < 1)
                mPos.y = mPos.y - minX + 1.0f;
            if (maxX > GetFixedWorld()->GetXSize() - 1)
                mPos.y = mPos.y - maxX + GetFixedWorld()->GetXSize() - 1.0f;
            if (minY < 1)
                mPos.x = mPos.x - minY + 1.0f;
            if (maxY > GetFixedWorld()->GetYSize() - 1)
                mPos.x = mPos.x - maxY + GetFixedWorld()->GetYSize() - 1.0f;
        } else {
            if (mPos.y < 1.0f)
                mPos.y = 1.0f;
            else if (mPos.y >= GetFixedWorld()->GetXSize() - 1)
                mPos.y = GetFixedWorld()->GetXSize() - 2;
            if (mPos.x < 1.0f)
                mPos.x = 1.0f;
            else if (mPos.x >= GetFixedWorld()->GetYSize() - 1)
                mPos.x = GetFixedWorld()->GetYSize() - 2;
        }
        FTilePt tile((int)mPos.y, (int)mPos.x);
        if (mReturning) {
            tile = mPlacement.GetOverrideLocation();
            EVec3 pos = tile.ToWorldSpace3();
        }
        if (mLastTile != tile && moved) {
            mLastTile = tile;
            bool valid = false;
            int inWorld;
            if ((inWorld = GetFixedWorld()->OutOfBounds(CTilePt(tile, 0)) ^ 1)) {
                PlacementData data;
                if (!mPlacement.GetObjectInHandInline()->GetContainer())
                    data.field_0x8 = 1;
                valid = mPlacement.IsLegalToPlaceAtLocation(tile, data) != 0;
                mPlacement.Place(tile, data);
            } else {
                PlacementData data;
                mPlacement.Pickup();
                mPlacement.Place(tile, data);
            }
            mPlacement.SetShaderToValidState(valid);
            CURTarget::Instance()->SetCursorHighlight(valid);
        }
    }
    if (mTrackOverlap)
        mPos.z += (mOverlapPos.z - mPos.z) * ESimsCam::s_newControlParms.mCursorHeightRate;
}

// In blueprint mode, with nothing carried: the object the action menu is for, or every object that
// may be picked up within half a tile of the cursor.
void InteractorModule::ObjectManipulator::UpdateObjectHighlights(EIObjectMan *man)
{
    if (mPlacement.mObject)
        return;
    if (BlueprintInteractor::m_blueprintMode) {
        UpdateOverlapIntersection(0);
        cXObject *selected = _gd.mHud->mActionMenu->GetSelectedObject();
        if (selected) {
            man->TurnOffAllHighlights(mPlayer);
            ISimInstance *instance = (ISimInstance *)selected->GetISimInstance();
            if (instance)
                instance->SetHighlight(1, true);
        } else {
            TNodeList<ISimInstance *> instances(true);
            man->GetObjects(instances);
            EBound3 area(0.0f);
            area.mMax.Set(mPos.x + 0.5f, mPos.y + 0.5f, 10.0f);
            area.mMin.Set(mPos.x - 0.5f, mPos.y - 0.5f, 0.0f);
            for (NLIteratorPtrType *it = instances.Head(); it; it = it->mNext) {
                ISimInstance *instance = (ISimInstance *)instances.GetValue(it);
                bool lit = false;
                const EBound3 *bounds = ((EBaseInstance *)((EStorable *)instance + 1))->GetBounds();
                if (bounds->Overlap(area)) {
                    cXObject *object = instance->mObject;
                    if (!object->GetData(0x22) && object->UserCanPickup()) {
                        OverlapData data(bounds, object);
                        UpdateOverlapIntersection(&data);
                        lit = true;
                    }
                }
                instance->SetHighlight(1, lit);
            }
        }
    } else {
        RaySceneObjectsIntersectTest(man);
    }
}

int InteractorModule::ObjectManipulator::GetIsCursorModelEnabled() const
{
    return mTrackOverlap;
}
