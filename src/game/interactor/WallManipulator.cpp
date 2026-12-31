// The game calls CTilePt's copies here.
#define CTILEPT_DECLARE_ONLY
#include "game/interactor/WallManipulator.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/InteractorManager.h"
#include "common/EGlobal.h"
#include "game/interactor/CameraManager.h"
#include "common/EVec3Length.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/ui/core/CURTarget.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/ui/targets/s2c/PCTTarget.h"
#include "game/interactor/InteractorInputManager.h"
#include "game/GameData.h"
#include "game/interactor/InteractorVisualizerInline.h"
#include "game/interactor/WallToolInline.h"
#include "game/simulator/core/ObjectIterator.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Commander.h"
#include "game/EHouse.h"
#include "game/EIWallPart.h"

// Wii: GetSingleton()->GetVisualizer()->CreateResources(*this), then the extents.
// The wall undo buffer goes with the tool; the members follow, last first.
InteractorModule::WallManipulator::~WallManipulator()
{
    if (GetFixedWorld())
        GetFixedWorld()->DestroyWallUndoBuffer(0);
}

void InteractorModule::WallManipulator::OnCreate()
{
    InteractorManager::GetVisualizer()->CreateResources(*this);
    mExtents.x = 0.5f;
    mExtents.y = 3.0f;
}

// Wii: DestroyResources(WallManipulator &); PS2 calls the shared DestroyResourceSet.
void InteractorModule::WallManipulator::OnDestroy()
{
    InteractorManager::GetVisualizer()->DestroyResourceSet(*this);
}

// Wii: visualizer.PreDraw(*this), inlined on PS2: the player's draw entry gets the player and
// the wall anchor's position, then goes into the house's draw table.
void InteractorModule::WallManipulator::PreDraw(InteractorVisualizer &visualizer)
{
    u32 id = GetPlayerId();
    visualizer.mOrderData[id]->mPlayer = id;
    visualizer.mOrderData[id]->mPos = GetAnchorDrawPos();
    _globals.mHouse->InsertHouseObject(visualizer.mOrderData[id]);
}

// Wii: ClearCameraFilter and CloseSession are calls; PS2 inlines both. The shader id is the
// one OnStart adds when the params ask for it.
void InteractorModule::WallManipulator::OnStop()
{
    if (BlueprintInteractor::m_blueprintMode)
        SetBlueprintModeInteractorChanging();
    ClearCameraFilterInline(mPlayer);
    InteractorManager::GetInputManager()->CloseSession(mPlayer);
    if (mParams.mFence) {
        InteractorResourceSet *set = InteractorManager::GetVisualizer()->GetInteractorResourceSet(this);
        if (set)
            set->RemoveShader(0x9B0C648D);
    }
    CURTarget::Instance()->DelVisibilityRef(field_0x64, "WallManipulator::OnStop");
    if (GetFixedWorld())
        GetFixedWorld()->DestroyWallUndoBuffer(0);
}

// Takes the params, keeps the fence's id (1 for the plain wall) and its shader, sets remove mode,
// puts the camera's target on the floor, opens the player's input session (thirteen buttons, the
// last repeating 0x1c, and both sticks), and offers the walls tutorial. Wii: Erase, the params'
// and WallData's operator=, GetTarget, OpenSession, SetCameraFilter and IsSellMode are calls;
// PS2 inlines them all.
void InteractorModule::WallManipulator::OnStart(const InteractorParams *params)
{
    mUndo.EraseInline();
    const InteractorInputManager::ButtonSemantic buttons[] = {
        {5, (InteractorInputManager::InteractorCommand)0},
        {6, (InteractorInputManager::InteractorCommand)4},
        {0x12, (InteractorInputManager::InteractorCommand)0x19},
        {0x13, (InteractorInputManager::InteractorCommand)0x1b},
        {0x18, (InteractorInputManager::InteractorCommand)5},
        {0x19, (InteractorInputManager::InteractorCommand)6},
        {0x1c, (InteractorInputManager::InteractorCommand)3},
        {0xa, (InteractorInputManager::InteractorCommand)2},
        {0x2f, (InteractorInputManager::InteractorCommand)9},
        {0x30, (InteractorInputManager::InteractorCommand)0xa},
        {0x31, (InteractorInputManager::InteractorCommand)0xb},
        {0x32, (InteractorInputManager::InteractorCommand)0xc},
        {0x1c, (InteractorInputManager::InteractorCommand)3},
    };
    mFlags = 0;
    const InteractorInputManager::StickSemantic sticks[] = {
        {0, 0, (InteractorInputManager::InteractorCommand)7},
        {0, 1, (InteractorInputManager::InteractorCommand)8},
        {1, 0, (InteractorInputManager::InteractorCommand)0xf},
        {1, 1, (InteractorInputManager::InteractorCommand)0x10},
    };
    mPlayer = params->mPlayer;
    mParams = *(const WallManipulatorParams *)params;
    if (mParams.mFence == 1) {
        mFlags |= 0x100;
        mFenceId = mParams.mData->mID;
    } else {
        mFenceId = 1;
    }
    if (mParams.mFence) {
        InteractorResourceSet *set = InteractorManager::GetVisualizer()->GetInteractorResourceSet(this);
        if (!set)
            return;
        set->AddShader(0x9B0C648D);
        mFlags |= 0x100;
        mWallData = mParams.GetWallData();
    } else {
        mFlags &= ~0x100;
    }
    if (mParams.mRemove) {
        mFlags |= 0x208;
        mFlags &= ~0x100;
    }
    mItemCount = 0;
    mAvailable = mParams.mAvailable;
    ESimsCam *camera = CameraManager::GetSingleton()->GetCamera();
    mPos = *camera->GetTarget();
    mPos.z = 0.0f;
    ClampPosToWorld(mPos);
    camera->SetMode((ESimsCam::CameraMode)2);
    mAxis[0] = EVec2(0.0f);
    mAxis[1] = EVec2(0.0f);
    mCamera = 0;
    InteractorManager::GetInputManager()->OpenSessionInline(mPlayer, this, 13, buttons, 4, sticks,
                                                            "WallManipulator", 100);
    SetCameraFilterInline(mPlayer);
    CURTarget::Instance()->AddVisibilityRef(field_0x64, "WallManipulator::OnStart");
    SetBaseCursorState(IsSellMode() ? 9 : 7);
    BlueprintInteractor::m_blueprintMode = 1;
    CheckAndReapplyBlueprintMode();
    SendBuildItemCountChangeEvent(mItemCount);
    _gd.mHud->TryCreateTutorialDialog((UISimulatorSupport::TutorialGUIManager::TutorialUnlockIndex)0x28,
                                      "intro_tool_walls_title", "intro_tool_walls", true, true, 0);
}

EVec3 *InteractorModule::WallManipulator::GetAnchorDrawPos()
{
    return &mAnchorDrawPos;
}

// Wii: mode 2 only in buy mode (IsBuyMode); PS2 has no such test.
// NON_MATCHING: 4 of 8 words. The game branches (andi, bnez with li 2 in the delay slot,
// move 0); every spelling tried compiles to the branch-free (flags >> 6) & 2: if/return,
// !test first, ternary, local, switch, bitfield, bool local, an inline IsBuyMode() ? 2 : 0,
// short, char and enum returns; round 5 added a long return and the Wii's nested IsBuyMode()
// test as a constant inline (both still folded). Only a float return keeps the branch.
#ifdef NON_MATCHING
int InteractorModule::WallManipulator::GetTexGenMode()
{
    if (mFlags & 0x80)
        return 2;
    return 0;
}
#endif

void InteractorModule::WallManipulator::Draw(InteractorVisualizer &visualizer)
{
    visualizer.Draw(*this);
}

// The Wii build also takes commands 0x1D and 0x1E.
void InteractorModule::WallManipulator::OnCommandUpdate(InteractorInputManager::InteractorCommand command, float value)
{
    switch (command) {
    case 7:
        mAxis[0].x = value;
        break;
    case 8:
        mAxis[0].y = value;
        break;
    case 15:
        mAxis[1].x = value;
        break;
    case 16:
        mAxis[1].y = value;
        break;
    }
}

// Command 3's release clears flag 0x10. The Wii build also clears commands 0x1D and 0x1E.
void InteractorModule::WallManipulator::OnCommandReleased(InteractorInputManager::InteractorCommand command)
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
    case 3:
        mFlags &= ~0x10;
        break;
    }
}

// In blueprint mode the direction commands move the cursor twenty units a repeat.
void InteractorModule::WallManipulator::OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value)
{
    switch (command) {
    case 9:
        if (BlueprintInteractor::m_blueprintMode)
            mAxis[0].y = 20.0f;
        break;
    case 10:
        if (BlueprintInteractor::m_blueprintMode)
            mAxis[0].y = -20.0f;
        break;
    case 11:
        if (BlueprintInteractor::m_blueprintMode)
            mAxis[0].x = -20.0f;
        break;
    case 12:
        if (BlueprintInteractor::m_blueprintMode)
            mAxis[0].x = 20.0f;
        break;
    }
}

f32 InteractorModule::WallManipulator::GetWallHeight() const
{
    return 3.0f;
}

InteractorModule::WallManipulator::WallManipulatorParams::WallManipulatorParams()
{
    mFence = 0;
    mRemove = 0;
    mAvailable = 0;
    mFireMarshall = 0;
    field_0x0 = 4;
    mData = 0;
    mStyle = 0;
}

// How many pieces the household can pay for; -1 without a limit, unlike the other two tools.
int InteractorModule::WallManipulator::CalculateAvailableItemCount(int price)
{
    if (!_globals.mEnableFreeItems) {
        int funds = GetSimulatorFunds();
        if (price)
            return funds / price;
    }
    return -1;
}

void InteractorModule::WallManipulator::ClearWallFadeOffList()
{
    for (int i = 0; i < (int)mFadedWalls.size(); i++)
        mFadedWalls[i]->SetForceFadeOff(false);
    mFadedWalls.clear();
}

inline int InteractorModule::WallManipulator::CalculateAvailableItemCountInline(int price)
{
    if (!_globals.mEnableFreeItems) {
        int funds = GetSimulatorFunds();
        if (price)
            return funds / price;
    }
    return -1;
}

inline int InteractorModule::WallManipulator::CanChangeTileAddInline(const CTilePt &tile, int segment)
{
    TileWalls walls = GetFixedWorld()->GetWall(tile);
    if (!walls.HasWall(segment) && LegalWallTile(tile, segment))
        return DoesNotConflictWithExistingArchitecture(tile, segment);
    return false;
}

int InteractorModule::WallManipulator::CanChangeTileAdd(const CTilePt &tile, int segment)
{
    TileWalls walls = GetFixedWorld()->GetWall(tile);
    if (walls.HasWall(segment) || !LegalWallTile(tile, segment))
        return false;
    return DoesNotConflictWithExistingArchitecture(tile, segment);
}

void InteractorModule::WallManipulator::IncrementSellCountForStyle(int style)
{
    bool found = false;
    for (int i = 0; i < (int)mSold.size(); i++) {
        if (mSold[i].mStyle == style) {
            mSold[i].mCount++;
            found = true;
            break;
        }
    }
    if (!found) {
        FenceSellCount sold;
        sold.mStyle = style;
        sold.mCount = 1;
        mSold.push_back(sold);
    }
}

#ifdef NON_MATCHING
// 1 of 65 words differs: the game tests the first flag with bnez, this with a compare to 1. The
// game has the 1 in a register before both tests, which only a compare to true gives here. Tried
// about thirty spellings, with the 1 as a named bool or int and with each test written each way.
void InteractorModule::WallManipulator::SendBuildItemCountChangeEvent(int count)
{
    CallbackData data;
    data.mCount = count;
    data.mSold = mSold;
    data.mArmed = false;
    if (IsAnchored() == true || IsRoomPreview())
        data.mArmed = true;
    NotifyClient(6, data, mParams);
    mSold.clear();
}
#endif

#ifdef NON_MATCHING
// 63 of 453 words differ, nearly all of them stack offsets: our frame is 16 bytes larger. The
// sold lists' allocator temporaries of cases 0x17 and 0x18 are where it comes from: with both
// cases after 0x1b the frame is the game's but the blocks are not in its order. The rest is the
// order in which case 0x1b's end stores mPicked and the flags. Tried: a CallbackData without the
// temporaries, one built by assignment or bound to a reference, cases 0x17 and 0x18 through an
// inline function, and the flag cleared before, inside and after the callback's setup.
// Command 0x1b picks up the fence of the section under the cursor. 9 to 0xc move the cursor in
// blueprint mode.
void InteractorModule::WallManipulator::OnCommandPressed(InteractorInputManager::InteractorCommand command, float value)
{
    switch (command) {
    case 0:
        if (!(mFlags & 1) && !(mFlags & 0x10)) {
            bool allowed;
            if (mFlags & 0x200)
                allowed = true;
            else
                allowed = mParams.mFireMarshall && mParams.mFireMarshall->AllowPlacement();
            if (allowed) {
                mFlags |= 3;
                UISimulatorSupport::play_sound(0x374BDCEA);
            } else {
                UISimulatorSupport::play_sound(0x6E2778B7);
            }
        } else {
            mFlags |= 0x20;
        }
        break;
    case 1:
        if (mFlags & 0x200)
            mFlags = (mFlags & ~1) | 0x1000;
        break;
    case 2:
        BlueprintInteractor::m_blueprintMode ^= 1;
        UISimulatorSupport::play_sound(0x427A1515);
        break;
    case 9:
        if (AllowCursorNavigate())
            mAxis[0].y = 20.0f;
        break;
    case 0xa:
        if (AllowCursorNavigate())
            mAxis[0].y = -20.0f;
        break;
    case 0xb:
        if (AllowCursorNavigate())
            mAxis[0].x = -20.0f;
        break;
    case 0xc:
        if (AllowCursorNavigate())
            mAxis[0].x = 20.0f;
        break;
    case 3:
        if (IsFree())
            mFlags |= 0x10;
        break;
    case 4:
        mFlags |= 0x40;
        break;
    case 0x17:
        if ((mFlags & 1) || (mFlags & 0x10) || (mFlags & 8)) {
            UISimulatorSupport::play_sound(0x6E2778B7);
        } else {
            CallbackData data;
            NotifyClient(7, data, mParams);
        }
        break;
    case 0x18:
        if ((mFlags & 1) || (mFlags & 0x10)) {
            UISimulatorSupport::play_sound(0x6E2778B7);
        } else {
            CallbackData data;
            NotifyClient(8, data, mParams);
        }
        break;
    case 0x19:
        OnUndoButton();
        break;
    case 0x1b:
        if (!(mFlags & 1) && !(mFlags & 0x10)) {
            EVec3 hit;
            ESimsCam *camera = CameraManager::GetSingleton()->GetCamera();
            mCamera = camera;
            EInstance *wall = FindClosestWall(hit, true);
            mCamera = 0;
            if (wall) {
                const EBound3 *bounds = wall->GetBounds();
                EVec3 start(bounds->mMin);
                SnapPositionToTile(start, start, kSnapCorner);
                EVec3 end(bounds->mMax);
                SnapPositionToTile(end, end, kSnapCorner);
                int side = GetVisibleSideOfWall(camera, start, end, 0);
                CTilePt from;
                CTilePt to;
                ConvertVertsToTiles(start, end, from, to);
                ForcePointDir(from, to);
                int direction = CTilePt::GetTileDirection(from, to);
                if (direction == 8)
                    break;
                int segment = TileWalls::DirToWallSeg(direction);
                CTilePt tile(from);
                CTilePt last(to);
                int diagonal = 0;
                EorGetAdjacentTile(segment, side == 0, diagonal, tile, last);
                TileWalls walls = GetFixedWorld()->GetWall(tile);
                int style = walls.GetStyle(segment);
                int fence = walls.HasFenceNotWall(segment);
                InteractorResourceSet *set = InteractorManager::GetVisualizer()->GetInteractorResourceSet(this);
                if (!set)
                    break;
                if (mParams.mFence)
                    set->RemoveShader(0x9B0C648D);
                mParams.mFence = fence;
                mParams.mRemove = 0;
                if (mParams.mFence)
                    mParams.mStyle = style;
                else
                    mParams.mStyle = 1;
                mParams.mData = UISimulatorSupport::GetFenceDataFromWallStyle(mParams.mStyle);
                if (!mParams.mData)
                    break;
                mParams.mAvailable = CalculateAvailableItemCountInline(mParams.mData->mPrice);
                mFenceId = mParams.mData->mID;
                if (mParams.mFence) {
                    set->AddShader(0x9B0C648D);
                    mFlags |= 0x100;
                } else {
                    mFlags &= ~0x100;
                }
                mWallData = mParams.GetWallData();
                mFlags &= ~0x200;
                CallbackData data;
                data.mPicked = &mParams.mData;
                NotifyClient(9, data, mParams);
            }
        }
        break;
    case 5:
        if (IsCmdDown(0x19))
            OnUndoButton();
        break;
    case 6:
        if (IsCmdDown(0x18))
            OnUndoButton();
        break;
    }
}
#endif

// Undoes the last wall change, or redoes it, and moves the money.
bool InteractorModule::WallManipulator::OnUndoButton()
{
    if (!mUndo.mType)
        return false;
    UndoRedoCommand command = mUndo;
    mUndo.EraseInline();
    switch (command.mType) {
    case 0x12d:
        mUndo.mType = 0x12c;
        mUndo.mFunds = command.mFunds;
        GetFixedWorld()->UndoWallChanges();
        SetSimulatorFunds(GetSimulatorFunds() + command.mFunds);
        UISimulatorSupport::play_sound(0x590D3A50);
        break;
    case 0x12c:
        mUndo.mType = 0x12d;
        mUndo.mFunds = command.mFunds;
        GetFixedWorld()->UndoWallChanges();
        SetSimulatorFunds(GetSimulatorFunds() - command.mFunds);
        UISimulatorSupport::play_sound(0xADC9A334);
        break;
    default:
        return false;
    }
    CallbackData data;
    NotifyClient(10, data, mParams);
    UISimulatorSupport::play_sound(0x2AAFF358);
    return true;
}

f32 InteractorModule::WallManipulator::GetAffectedWallHeight() const
{
    return 3.0f;
}

int InteractorModule::WallManipulator::GetIsDrawingEnabled() const
{
    return mDrawingEnabled;
}

EVec3 &InteractorModule::WallManipulator::GetAnchorPos()
{
    return mAnchor;
}

// The Wii reads each component again on the taken side, as a macro would.
int InteractorModule::WallManipulator::FillRoomEndpointsArray(EVec3 *points)
{
    f32 minX = mSnapPos.x < mAnchor.x ? mSnapPos.x : mAnchor.x;
    f32 maxX = mAnchor.x < mSnapPos.x ? mSnapPos.x : mAnchor.x;
    f32 minY = mSnapPos.y < mAnchor.y ? mSnapPos.y : mAnchor.y;
    f32 maxY = mAnchor.y < mSnapPos.y ? mSnapPos.y : mAnchor.y;
    points[0] = EVec3(minX, minY, 0.0f);
    points[1] = EVec3(maxX, minY, 0.0f);
    points[2] = EVec3(maxX, maxY, 0.0f);
    points[3] = EVec3(minX, maxY, 0.0f);
    return 1;
}

// Builds one section with the tool's fence and no paper on either side. True when it is there.
bool InteractorModule::WallManipulator::AddWallAtTile(const CTilePt &tile, TileWalls &walls, int segment)
{
    if (!CanChangeTileAddInline(tile, segment))
        return false;
    cFixedWorld *world = GetFixedWorld();
    if (!walls.HasWall(segment) || mFenceId != walls.GetStyle(segment)) {
        walls.AddWall(segment);
        walls.SetStyle(mFenceId, segment);
        walls.SetPattern(0, segment, 0);
        world->SetWall(tile, walls);
        CTilePt adjacent(tile);
        TileWalls::GetAdjacentTile(segment, &adjacent);
        int opposite = TileWalls::GetOppositeSegment(segment);
        TileWalls adjacentWalls = world->GetWall(adjacent);
        adjacentWalls.SetPattern(0, opposite, 0);
        world->SetWall(adjacent, adjacentWalls);
    }
    return true;
}

// Both tiles a section touches must be the player's to edit, and nothing that is held, moving or
// a Sim may stand on them; a Sim's route is dropped.
bool InteractorModule::WallManipulator::LegalWallTile(const CTilePt &tile, int segment)
{
    cFixedWorld *world = GetFixedWorld();
    if (segment == 0) {
        if (!world->OutOfBuildingBounds(tile, false) && world->MayEditTile(tile))
            return true;
        return false;
    }
    CTilePt adjacent(tile);
    TileWalls::GetAdjacentTile(segment, &adjacent);
    if (world->OutOfBuildingBounds(tile, false) || world->OutOfBuildingBounds(adjacent, false))
        return false;
    if (!world->MayEditTile(tile) || !world->MayEditTile(adjacent))
        return false;
    for (int i = 0; i < 2; i++) {
        for (ObjectIterator it(i == 0 ? tile : adjacent, ObjectIterator::kAll); !it.finished(); ++it) {
            cXObject *object = *it;
            if (object->GetData(0x22) == 0) {
                if (object->GetType() == 2) {
                    XRoute *route = object->GetPerson()->GetCurrentRoute();
                    if (route)
                        route->mValid = false;
                    return false;
                }
                if (object->GetData(0x3e) > 0)
                    return false;
                cXMTObject *part = object->GetMTObject();
                if (part) {
                    for (part = part->GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
                        if (part->GetData(0x3e) > 0)
                            return false;
                    }
                }
            }
        }
        if (adjacent == tile)
            break;
    }
    return true;
}

// Works the rooms out again; true while there are fewer than twenty inside ones.
bool InteractorModule::WallManipulator::PreviewNRooms()
{
    GetFixedWorld()->ComputeRooms(0);
    int count = 0;
    RoomManager *manager = GetRoomManager();
    const RoomMap &rooms = manager->GetRoomCollection();
    for (RoomMapConstIterator it = rooms.begin(); it != rooms.end(); it++) {
        Room *room = manager->GetRoom(it);
        if (room->mUsed && !room->IsOutside())
            count++;
    }
    return count < 20;
}

bool InteractorModule::WallManipulator::SubmitLine(const EVec3 &start, const EVec3 &end, int &count,
                                                   bool apply, bool remove)
{
    CTilePt first;
    CTilePt last;
    EVec3 from(start + field_0x1e4);
    EVec3 to(end + field_0x1e4);
    ConvertVertsToTiles(from, to, first, last);
    int direction = CTilePt::GetTileDirection(first, last);
    count = -1;
    if (remove == true) {
        int side = GetVisibleSideOfWall(CameraManager::GetSingleton()->GetCamera(), from, to, 0);
        count = HandleDeleteLine(first, last, direction, -side);
    } else {
        count = HandleAddLine(first, last, direction, 0);
    }
    return count != -1;
}

// Builds along the line; when a section can't go in, the ones before it come out again.
int InteractorModule::WallManipulator::HandleAddLine(const CTilePt &start, const CTilePt &end,
                                                     const int &direction, int side)
{
    if (direction == 8)
        return -1;
    cFixedWorld *world = GetFixedWorld();
    CTilePt tile(start);
    int segment = TileWalls::DirToWallSeg(direction);
    TileWalls walls;
    int count = 0;
    bool failed = false;
    while (!(tile == end) && !world->OutOfBuildingBounds(tile, false)) {
        walls = world->GetWall(tile);
        if (walls.CanAdd(segment)) {
            if (!world->OutOfBuildingBounds(tile, (segment & 0x30) != 0))
                AddWallAtTile(tile, walls, segment);
            else
                failed = true;
        } else {
            failed = true;
        }
        tile += CTilePt::sDirections[direction];
        tile.mLevel = 1;
        count++;
    }
    if (failed) {
        while (tile != start) {
            tile -= CTilePt::sDirections[direction];
            tile.mLevel = 1;
            walls = world->GetWall(tile);
            if (CanChangeTileDelete(tile, segment))
                ERoom::DeleteWallAtTile(tile, walls, segment);
        }
        count = 0;
    }
    if (count == 0)
        return -1;
    return count;
}

// Each object on the tile that asks for a wall keeps it: bits 0x100 to 0x800 of its wall flags are
// the sides (data 1 is its direction) that can't have one.
int InteractorModule::WallManipulator::DoesNotConflictWithExistingArchitecture(const CTilePt &tile, int segment)
{
    int error = 0; // the Wii sets it too, and neither build reads it
    cFixedWorld *world = GetFixedWorld();
    TileWalls walls = world->GetWall(tile);
    if (!world->MayEditTile(tile))
        return false;
    int allowed = walls.CanAdd(segment);
    if (allowed) {
        ObjectIterator it(tile, ObjectIterator::kAll);
        switch (segment) {
        case 0x10:
        case 0x20:
            for (; !it.finished(); ++it) {
                if ((*it)->GetType() != 9) {
                    allowed = false;
                    if (!error)
                        error = 0xb;
                    break;
                }
            }
        case 1:
        case 2:
            for (; !it.finished(); ++it) {
                cXObject *object = *it;
                if (object->GetType() != 2) {
                    s16 flags = object->GetData(0xd);
                    int side = TileWalls::RotateSegment(segment, ((8 - object->GetData(1)) & 7) >> 1);
                    if ((side == 1 && (flags & 0x800)) || (side == 8 && (flags & 0x400)) ||
                        (side == 2 && (flags & 0x100)) || (side == 4 && (flags & 0x200))) {
                        allowed = false;
                        if (!error)
                            error = 0xb;
                        break;
                    }
                }
            }
            if (allowed) {
                CTilePt adjacent(tile);
                if (segment == 1)
                    adjacent += CTilePt((eCTilePtDir)2, 0);
                else
                    adjacent += CTilePt((eCTilePtDir)0, 0);
                if (!world->MayEditTile(adjacent))
                    return false;
                CTilePt where(adjacent);
                int opposite = TileWalls::RotateSegment(segment, 2);
                it = ObjectIterator(where, ObjectIterator::kAll);
                for (; !it.finished(); ++it) {
                    cXObject *object = *it;
                    if (object->GetType() != 2) {
                        s16 flags = object->GetData(0xd);
                        int side = TileWalls::RotateSegment(opposite, ((8 - object->GetData(1)) & 7) >> 1);
                        if ((side == 1 && (flags & 0x800)) || (side == 8 && (flags & 0x400)) ||
                            (side == 2 && (flags & 0x100)) || (side == 4 && (flags & 0x200))) {
                            allowed = false;
                            break;
                        }
                    }
                }
            }
            break;
        }
    }
    return allowed;
}

// Whether the section may come down: it must be what the tool is set to remove, on tiles the
// player may edit, and no object may need it (bits 1 to 8 of the wall flags). A door or a window
// answers for its own kind of section.
int InteractorModule::WallManipulator::CanChangeTileDelete(const CTilePt &tile, int segment)
{
    cFixedWorld *world = GetFixedWorld();
    TileWalls walls = world->GetWall(tile);
    bool wall = walls.HasWallNotFence(segment);
    int any = walls.HasWall(segment);
    bool fence = false;
    if (any && IsFenceStyle(walls.GetStyle(segment)))
        fence = true;
    if (!any)
        return false;
    if ((mFlags & 0x100) && !fence)
        return false;
    if (!(mFlags & 0x100) && !(mFlags & 0x200) && !wall)
        return false;
    int allowed = true;
    if (!world->MayEditTile(tile))
        return false;
    switch (segment) {
    case 1:
    case 2: {
        for (ObjectIterator it(tile, ObjectIterator::kAll); !it.finished(); ++it) {
            cXObject *object = *it;
            if (object->GetType() == 8) {
                int style = walls.GetStyle(segment);
                if (IsDoorlikeStyle(style) || IsWindowStyle(style)) {
                    s16 flags = object->GetData(0xd);
                    int side = TileWalls::RotateSegment(segment, ((8 - object->GetData(1)) & 7) >> 1);
                    if ((side == 1 && (flags & 8)) || (side == 8 && (flags & 4)) ||
                        (side == 2 && (flags & 1)) || (side == 4 && (flags & 2)))
                        allowed = false;
                }
                break;
            }
            if (object->GetType() != 8 && object->GetType() != 2) {
                s16 flags = object->GetData(0xd);
                int side = TileWalls::RotateSegment(segment, ((8 - object->GetData(1)) & 7) >> 1);
                if ((side == 1 && (flags & 8)) || (side == 8 && (flags & 4)) ||
                    (side == 2 && (flags & 1)) || (side == 4 && (flags & 2))) {
                    allowed = false;
                    break;
                }
            }
        }
        if (allowed) {
            CTilePt adjacent(tile);
            if (segment == 1)
                adjacent += CTilePt::sDirections[2];
            else
                adjacent += CTilePt::sDirections[0];
            if (!world->MayEditTile(adjacent))
                return false;
            int opposite = TileWalls::RotateSegment(segment, 2);
            for (ObjectIterator it(adjacent, ObjectIterator::kAll); !it.finished(); ++it) {
                cXObject *object = *it;
                if (object->GetType() != 8 && object->GetType() != 2) {
                    s16 flags = object->GetData(0xd);
                    int side = TileWalls::RotateSegment(opposite, ((8 - object->GetData(1)) & 7) >> 1);
                    if ((side == 1 && (flags & 8)) || (side == 8 && (flags & 4)) ||
                        (side == 2 && (flags & 1)) || (side == 4 && (flags & 2))) {
                        allowed = false;
                        break;
                    }
                }
            }
        }
        break;
    }
    case 0x10:
    case 0x20:
        break;
    }
    return allowed;
}

// Takes the sections along the line down and counts them, with what the fences and the paper on
// both sides give back. -1 when nothing changed, 0 when only another style of fence did.
int InteractorModule::WallManipulator::HandleDeleteLine(const CTilePt &start, const CTilePt &end,
                                                        const int &direction, int side)
{
    if (direction == 8)
        return 0;
    cFixedWorld *world = GetFixedWorld();
    CTilePt tile(start);
    int count = -1;
    int segment = TileWalls::DirToWallSeg(direction);
    TileWalls walls;
    while (!(tile == end) && !world->OutOfBuildingBounds(tile, false)) {
        walls = world->GetWall(tile);
        int present;
        if (mFlags & 0x200)
            present = walls.HasWall(segment);
        else if (mFlags & 0x100)
            present = walls.HasFenceNotWall(segment);
        else
            present = walls.HasWallNotFence(segment);
        if (present && CanChangeTileDelete(tile, segment)) {
            if (mFlags & 0x100) {
                int style = walls.GetStyle(segment);
                if (style != mFenceId) {
                    IncrementSellCountForStyle(style);
                    if (count == -1)
                        count = 0;
                } else {
                    if (count == -1)
                        count = 1;
                    else
                        count++;
                }
            } else if (!(mFlags & 0x200)) {
                CTilePt adjacent;
                TileWalls adjacentWalls;
                int pattern = walls.GetPattern(segment, 0);
                if (pattern)
                    IncrementSellCountForPattern(pattern, mSoldPaper);
                adjacent = tile;
                TileWalls::GetAdjacentTile(segment, &adjacent);
                adjacentWalls = world->GetWall(adjacent);
                pattern = adjacentWalls.GetPattern(TileWalls::GetOppositeSegment(segment), 0);
                if (pattern)
                    IncrementSellCountForPattern(pattern, mSoldPaper);
                if (count == -1)
                    count = 1;
                else
                    count++;
            } else if (walls.HasFenceNotWall(segment)) {
                IncrementSellCountForStyle(walls.GetStyle(segment));
                if (count == -1)
                    count = 0;
            } else if (walls.HasWallNotFence(segment)) {
                IncrementSellCountForStyle(1);
                CTilePt adjacent;
                TileWalls adjacentWalls;
                int pattern = walls.GetPattern(segment, 0);
                if (pattern)
                    IncrementSellCountForPattern(pattern, mSoldPaper);
                adjacent = tile;
                TileWalls::GetAdjacentTile(segment, &adjacent);
                int opposite = TileWalls::GetOppositeSegment(segment);
                adjacentWalls = world->GetWall(adjacent);
                pattern = adjacentWalls.GetPattern(opposite, 0);
                if (pattern)
                    IncrementSellCountForPattern(pattern, mSoldPaper);
                if (count == -1)
                    count = 1;
                else
                    count++;
            }
            ERoom::DeleteWallAtTile(tile, walls, segment);
        }
        tile += CTilePt::sDirections[direction];
        tile.mLevel = 1;
    }
    return count;
}

// The sections the line would build, or with `remove` the ones it would take down, as a negative
// number. `any` says whether one of them can change.
int InteractorModule::WallManipulator::GetWallLineCost(const EVec3 &start, const EVec3 &end, bool &any,
                                                       bool remove)
{
    any = false;
    CTilePt first;
    CTilePt last;
    EVec3 from(start);
    EVec3 to(end);
    ConvertVertsToTiles(from, to, first, last);
    int direction = CTilePt::GetTileDirection(first, last);
    if (direction == 8)
        return 0;
    cFixedWorld *world = GetFixedWorld();
    int segment = TileWalls::DirToWallSeg(direction);
    CTilePt tile(first);
    bool done = false;
    int cost = 0;
    s8 level = 1;
    while (!done) {
        if (remove) {
            if (CanChangeTileDelete(tile, segment)) {
                any = true;
                if (mFlags & 0x100)
                    cost--;
                else
                    cost--;
            }
        } else {
            if (CanChangeTileAdd(tile, segment)) {
                any = true;
                cost++;
            }
        }
        tile = tile + CTilePt::sDirections[direction];
        tile.mLevel = level;
        done = false;
        if (world->OutOfBuildingBounds(tile, false) || tile == last)
            done = true;
    }
    return cost;
}

// Builds the wall from the anchor to the cursor if the household has enough sections, and keeps
// what it cost for undoing.
bool InteractorModule::WallManipulator::FinalizePlacement()
{
    mUndo.EraseInline();
    EVec3 from(mAnchor);
    EVec3 to(mSnapPos);
    bool any = false;
    int cost = GetWallLineCost(from, to, any, false);
    if (!any)
        return false;
    bool unlimited = false;
    if (_globals.mEnableFreeItems || mAvailable == -1)
        unlimited = true;
    if (!unlimited && cost > mAvailable)
        return false;
    GetFixedWorld()->PrepareWallUndoBuffer(0);
    int count = 0;
    if (!SubmitLine(from, to, count, true, false)) {
        GetFixedWorld()->UndoWallChanges();
        return false;
    }
    int result = _globals.mHouse->mWalls->PreviewWallBuild(IsFenceMode());
    if (result == 0) {
        if (!unlimited)
            mAvailable -= cost;
        int price = mParams.mData ? mParams.mData->mPrice : 0;
        mUndo.mType = 0x12d;
        mUndo.mFunds = cost * price;
        GetFixedWorld()->CommitWallChanges();
        return true;
    }
    if (result == 1) {
        mHelpDialog.mConfig = true;
        mFlags &= ~0x10;
        mHelpDialog.SpawnHelpDialog("warning", "bb_room_limit", 0, true, "ok");
    }
    GetFixedWorld()->UndoWallChanges();
    return false;
}

// Takes the walls along the line down. When that leaves more rooms than there may be, the whole
// wall the line is part of goes instead.
bool InteractorModule::WallManipulator::FinalizeWallDel(const EVec3 &start, const EVec3 &end, int &count)
{
    count = 0;
    GetFixedWorld()->PrepareWallUndoBuffer(0);
    int removed = 0;
    if (!SubmitLine(start, end, removed, true, true)) {
        GetFixedWorld()->UndoWallChanges();
        return false;
    }
    bool fence = (mFlags & 0x100) != 0; // IsFenceMode as an inline call gives other code
    PreviewNRooms();
    if (_globals.mHouse->mWalls->PreviewWallBuild(fence)) {
        GetFixedWorld()->UndoWallChanges();
        GetFixedWorld()->PrepareWallUndoBuffer(0);
        CTilePt first;
        CTilePt last;
        ConvertVertsToTiles(start, end, first, last);
        int segment = TileWalls::DirToWallSeg(CTilePt::GetTileDirection(first, last));
        _globals.mHouse->mWalls->DeleteERoomWallContainingSegment(segment, first, last);
        if (_globals.mHouse->mWalls->PreviewWallBuild(fence)) {
            GetFixedWorld()->UndoWallChanges();
            return false;
        }
    }
    if (mAvailable != -1 && removed != -1)
        mAvailable += removed;
    if (removed == -1)
        count = 0;
    else
        count = removed;
    GetFixedWorld()->CommitWallChanges();
    return true;
}

// The same two jobs for the four walls of a room.
bool InteractorModule::WallManipulator::FinalizeRoom()
{
    mUndo.EraseInline();
    EVec3 points[4];
    FillRoomEndpointsArray(points);
    if (IsSellMode()) {
        int total = 0;
        int count = 0;
        mUndoWalls = GetFixedWorld()->CreateWallUndoBuffer();
        for (int i = 0; i < 4; i++) {
            FinalizeWallDel(points[i], points[(i + 1) % 4], count);
            total += count;
        }
        GetFixedWorld()->PrepareWallUndoBuffer(mUndoWalls);
        GetFixedWorld()->DestroyWallUndoBuffer(mUndoWalls);
        mUndoWalls = 0;
        int price = mParams.mData ? mParams.mData->mPrice : 0;
        mUndo.mType = 0x12c;
        mUndo.mFunds = total * price;
        return true;
    }
    bool any[4];
    int total = 0;
    for (int i = 0; i < 4; i++) {
        int cost = GetWallLineCost(points[i], points[(i + 1) % 4], any[i], false);
        if (any[i])
            total += cost;
    }
    bool unlimited = false;
    if (_globals.mEnableFreeItems || mAvailable == -1)
        unlimited = true;
    if (!unlimited && total > mAvailable)
        return false;
    GetFixedWorld()->PrepareWallUndoBuffer(0);
    int count = 0;
    for (int i = 0; i < 4; i++) {
        if (any[i])
            SubmitLine(points[i], points[(i + 1) % 4], count, true, false);
    }
    int result = _globals.mHouse->mWalls->PreviewWallBuild(IsFenceMode());
    if (result == 0) {
        if (!unlimited)
            mAvailable -= total;
        int price = mParams.mData ? mParams.mData->mPrice : 0;
        mUndo.mType = 0x12d;
        mUndo.mFunds = total * price;
        GetFixedWorld()->CommitWallChanges();
        return true;
    }
    if (result == 1) {
        mHelpDialog.mConfig = true;
        mFlags &= ~0x10;
        mHelpDialog.SpawnHelpDialog("warning", "bb_room_limit", 0, true, "ok");
    }
    GetFixedWorld()->UndoWallChanges();
    return false;
}

void InteractorModule::WallManipulator::HandleFinalizeRequest()
{
    mSold.clear();
    bool done = false;
    if (mFlags & 0x80) {
        if (mFlags & 0x10) {
            done = FinalizeRoom();
        } else if (IsDestructMode()) {
            mUndo.EraseInline();
            ClearWallFadeOffList();
            int count = 0;
            done = FinalizeWallDel(mAnchor, mSnapPos, count);
            int price = mParams.mData ? mParams.mData->mPrice : 0;
            mUndo.mType = 0x12c;
            mUndo.mFunds = count * price;
        } else {
            done = FinalizePlacement();
        }
    }
    if (mParams.mFireMarshall)
        mParams.mFireMarshall->UpdateFireCode();
    mFlags &= ~0x20;
    if (done == true) {
        GetObjectModule()->InvalidateAllRoutes();
        mAnchor = mPos;
        mFlags &= ~0x15;
        if (!(mFlags & 0x200))
            mFlags &= ~8;
        CommitTransaction(0);
    } else {
        UISimulatorSupport::play_sound(0x6E2778B7);
    }
}

// Tells the panel what was built and what came down, and starts counting again.
void InteractorModule::WallManipulator::CommitTransaction(int state)
{
    CallbackData data;
    data.mPicked = &mParams.mData;
    if (mAvailable == -1)
        data.mCount = 0;
    else
        data.mCount = mAvailable - mParams.mAvailable;
    data.mSold.reserve(mSold.size());
    for (int i = 0; i < (int)mSold.size(); i++) {
        FenceSellCount sold;
        sold.mStyle = mSold[i].mStyle;
        sold.mCount = mSold[i].mCount;
        data.mSold.push_back(sold);
    }
    mSold.clear();
    data.mSoldPaper.reserve(mSoldPaper.size());
    for (int i = 0; i < (int)mSoldPaper.size(); i++) {
        PatternSellCount sold;
        sold.mPattern = mSoldPaper[i].mPattern;
        sold.mCount = mSoldPaper[i].mCount;
        data.mSoldPaper.push_back(sold);
    }
    mSoldPaper.clear();
    data.mSoldFloors.reserve(mSoldFloors.size());
    for (int i = 0; i < (int)mSoldFloors.size(); i++) {
        InvStock sold;
        sold.mIndex = mSoldFloors[i].mIndex;
        sold.mCount = mSoldFloors[i].mCount;
        data.mSoldFloors.push_back(sold);
    }
    mSoldFloors.clear();
    NotifyClient(state, data, mParams);
    mItemCount = 0;
    mParams.mAvailable = mAvailable;
    GlobalDispatch(0x86, 0);
    GlobalDispatch(0x94, 0);
    GlobalDispatch(0x8b, 1);
}

// The library functions. fabsf is GCC's builtin, one abs.s; the other two are calls.
extern "C" {
float fabsf(float);
float cosf(float);
float sinf(float);
}

inline int InteractorModule::WallManipulator::CountWallsInRoomSelection()
{
    mItemCount = 0;
    int total = 0;
    EVec3 corners[4];
    if (!FillRoomEndpointsArray(corners))
        return 0;
    for (int i = 0; i < 4; i++) {
        int count = CheckForAffectedWalls(corners[i], corners[(i + 1) % 4]);
        if (count == -1)
            return -1;
        total += count;
    }
    return total;
}

// The flag bit 0x80: the line runs along an axis or a diagonal, or the room's four sides can be
// built, and the family can pay for it. Without a mode of its own, a line over walls deletes them.
void InteractorModule::WallManipulator::ValidateWallSegment()
{
    int valid = 0;
    mItemCount = 0;
    mSectionCount = 0;
    field_0x1e4 = EVec3(0.0f);
    if (mFlags & 0x10) {
        mSectionCount = CountWallsInRoomSelection();
        if (mItemCount) {
            if (IsSellMode()) {
                valid = mSectionCount > 0;
            } else if (mItemCount > mSectionCount) {
                if (mItemCount <= mAvailable)
                    valid = 1;
                else
                    valid = mAvailable == -1;
            }
        }
    } else {
        EVec3 direction = mSnapPos - mAnchor;
        direction.z = 0.0f;
        NormalizeOnGround(direction);
        f32 skew = fabsf(fabsf(direction.x) - fabsf(direction.y));
        if (direction.x == 0.0f || direction.y == 0.0f || skew < 0.001f)
            valid = 1;
        if (valid == 1) {
            EVec3 from(mAnchor);
            EVec3 to(mSnapPos);
            GetVisibleSideOfWall(CameraManager::GetSingleton()->GetCamera(), from, to, &field_0x1e4);
            from += field_0x1e4;
            to += field_0x1e4;
            mItemCount = 0;
            mSectionCount = CheckForAffectedWalls(from, to);
            if (mSectionCount != -1) {
                if (mSectionCount == 0) {
                    if (!(mFlags & 0x200))
                        mFlags = (mFlags | 4) & ~8;
                    else
                        valid = 0;
                } else if (!(mFlags & 0x200)) {
                    mFlags = (mFlags | 8) & ~4;
                }
            } else {
                valid = 0;
            }
        }
    }
    if (valid == 1)
        mFlags |= 0x80;
    else
        mFlags &= ~0x80;
}

inline void InteractorModule::WallManipulator::HandleSwapRequest()
{
    mFlags = 0;
    UISimulatorSupport::play_sound(0x64AC15);
    CommitTransaction(5);
}
inline void InteractorModule::WallManipulator::HandleExitRequest()
{
    if ((mFlags & 1) || (mFlags & 0x10)) {
        UISimulatorSupport::play_sound(0x2AAFF358);
        mFlags &= ~0x55;
        if (!(mFlags & 0x200))
            mFlags &= ~8;
    } else {
        mFlags &= ~0x40;
        OnCommandPressed((InteractorInputManager::InteractorCommand)0x18, 0.0f);
    }
}

// The cursor's frame. While a line is drawn its end is the nearest point of eight directions from
// the anchor, 45 degrees apart.
void InteractorModule::WallManipulator::Update(float seconds)
{
    if (!mCamera)
        return;
    ClearWallFadeOffList();
    mSold.clear();
    if (BlueprintInteractor::m_blueprintMode) {
        SetCameraRotationPoint(mPos);
        Interactor::Update(seconds);
        mDrawingEnabled = 1;
    } else if ((mFlags & 1) || (mFlags & 0x10)) {
        mDrawingEnabled = 1;
        ParseControls();
        if (!field_0x48) {
            mCamera->SetTarget(mPos);
            SetNewArrowPosition(CalculateArrowPos(mPos));
        } else {
            RayManipulator::Update(seconds);
        }
    } else {
        RayManipulator::Update(seconds);
        mDrawingEnabled = CurrentHitPointisValid();
    }
    bool valid = IsValidWallSegment();
    bool on = true;
    if (!IsAnchored() && !IsRoomPreview())
        valid = on;
    if (mFlags & 2)
        valid = on;
    CURTarget::Instance()->SetCursorHighlight(valid);
    UpdateStickState();
    if (CallFabsf(mAxis[0].x) == 20.0f)
        mAxis[0].x *= 0.05f;
    if (CallFabsf(mAxis[0].y) == 20.0f)
        mAxis[0].y *= 0.05f;
    if (mFlags & 2) {
        SnapPositionToTile(mPos, mSnapPos, kSnapCorner);
        SetAnchorPoint(mSnapPos);
        SetAnchorPointDrawPos(mSnapPos);
        if (BlueprintInteractor::m_blueprintMode) {
            if (mAxis[0].x == 0.0f && mAxis[0].y == 0.0f) {
                EVec2 up(0.0f, 1.0f);
                MoveCursorOneTileAlongCameraTargetVector(mPos, up, mCamera, kSnapCorner);
            } else {
                MoveCursorOneTileAlongCameraTargetVector(mPos, mAxis[0], mCamera, kSnapCorner);
            }
        }
        mFlags &= ~2;
    } else if (BlueprintInteractor::m_blueprintMode) {
        if (mFlags & 0x800)
            MoveCursorOneTileAlongCameraTargetVector(mPos, mAxis[0], mCamera, kSnapCorner);
        else
            MoveCursorAlongCameraTargetVector(mPos, mAxis[0], mCamera, mCamera->GetCursorSpeed());
    }
    ClampPosToWorld(mPos);
    if (!(mFlags & 1) && !(mFlags & 0x10)) {
        mItemCount = 0;
        SnapPositionToTile(mPos, mSnapPos, kSnapCorner);
        SetAnchorPoint(mSnapPos);
        SetAnchorPointDrawPos(mSnapPos);
    } else {
        EVec3 end(mPos);
        if (!(mFlags & 0x10)) {
            f32 length = Mag(mAnchor - mPos);
            EVec3 point(0.0f);
            if (length > 1.0f) {
                f32 nearest = 3.4028235e38f;
                for (int i = 0; i < 360; i += 45) {
                    f32 angle = i * 0.017453294f;
                    point.x = mAnchor.x + cosf(angle) * length;
                    point.y = mAnchor.y + sinf(angle) * length;
                    f32 distance = Mag(mPos - point);
                    if (distance < nearest) {
                        end = point;
                        nearest = distance;
                    }
                }
            }
        }
        SnapPositionToTile(mPos, mSnapPos, kSnapCorner);
        SnapPositionToTile(end, mSnapPos, kSnapCorner);
        ValidateWallSegment();
    }
    if (BlueprintInteractor::m_blueprintMode != BlueprintInteractor::m_lastBlueprintMode) {
        if (BlueprintInteractor::m_blueprintMode)
            EnterBlueprintMode(false);
        else
            ExitBlueprintMode();
        BlueprintInteractor::m_lastBlueprintMode = BlueprintInteractor::m_blueprintMode;
    }
    if (mFlags & 0x20)
        HandleFinalizeRequest();
    if (mFlags & 0x1000)
        HandleSwapRequest();
    SendBuildItemCountChangeEvent(mItemCount);
    if (mFlags & 0x40)
        HandleExitRequest();
}
