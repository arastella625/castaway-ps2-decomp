// The game calls CTilePt's copies here (SubmitPaperLine).
#define CTILEPT_DECLARE_ONLY
#include "game/interactor/WallPainter.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/InteractorVisualizerInline.h"
#include "game/interactor/WallToolInline.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/ui/core/CURTarget.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/interactor/CameraManager.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "common/EGlobal.h"
#include "common/EVec3Length.h"
#include "engine/graphics/EInstance.h"
#include "game/EHouse.h"
#include "game/GameData.h"

namespace InteractorModule {

u32 WallPainter::GetShaderID()
{
    return ((const PaperInfo *)mTile)->mShaderId;
}

int WallPainter::GetIsAnchorDrawingOn() const
{
    return mAnchorDrawingOn;
}

EVec3 &WallPainter::GetAnchorPos()
{
    return mAnchor;
}

EVec3 &WallPainter::GetAnchorDrawPos()
{
    return mAnchorDrawPos;
}

// Half a tile above the walls.
f32 WallPainter::GetPaperToolHeight() const
{
    return 3.5f;
}

f32 WallPainter::GetWallHeight() const
{
    return 3.0f;
}

}

// Wii: ClearCameraFilter and CloseSession are calls; PS2 inlines both, as in
// WallManipulator::OnStop.
void InteractorModule::WallPainter::OnStop()
{
    if (BlueprintInteractor::m_blueprintMode)
        ExitBlueprintMode();
    ClearCameraFilterInline(mPlayer);
    InteractorManager::GetInputManager()->CloseSession(mPlayer);
    CURTarget::Instance()->DelVisibilityRef(field_0x64, "WallPainter::OnStop");
    if (GetFixedWorld())
        GetFixedWorld()->DestroyWallUndoBuffer(0);
}

void InteractorModule::WallPainter::Draw(InteractorVisualizer &visualizer)
{
    visualizer.Draw(*this);
}

InteractorModule::WallPainter::WallPainterParams::WallPainterParams()
{
    mRemove = 0;
    mAvailable = 0;
    field_0x0 = 5;
    mIndex = 0;
    mTile = 0;
}

InteractorModule::WallPainter::~WallPainter()
{
    if (GetFixedWorld())
        GetFixedWorld()->DestroyWallUndoBuffer(0);
}

void InteractorModule::WallPainter::OnCreate()
{
    InteractorManager::GetVisualizer()->CreateResources(*this);
    mExtents.x = 0.5f;
    mExtents.y = 3.0f;
}

void InteractorModule::WallPainter::OnDestroy()
{
    InteractorManager::GetVisualizer()->DestroyResourceSet(*this);
}

void InteractorModule::WallPainter::OnCommandReleased(InteractorInputManager::InteractorCommand command)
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
    case 2:
        if (mFlags & 0x10) {
            int pending = mFlags & 0x1000;
            mFlags &= ~0x10;
            if (pending)
                mFlags |= 0x800;
        }
        break;
    }
}

void InteractorModule::WallPainter::OnCommandUpdate(InteractorInputManager::InteractorCommand command, float value)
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

void InteractorModule::WallPainter::PreDraw(InteractorVisualizer &visualizer)
{
    InteractorResourceSet *set = visualizer.GetInteractorResourceSet(this);
    if (set) {
        EOrderTableData *data = set->GetOrderTableData(0);
        if (data) {
            data->mPlayer = GetPlayerId();
            _globals.mHouse->InsertHouseObject(data);
        }
    }
}

// How many rolls the household can pay for; without a limit with the free-build cheat on.
int InteractorModule::WallPainter::CalculateAvailableItemCount(int price)
{
    if (!_globals.mEnableFreeItems) {
        int funds = GetSimulatorFunds();
        if (price)
            return funds / price;
    }
    return 0x7fffffff;
}

// Paper taken down is worth nothing.
int InteractorModule::WallPainter::calc_paper_price(const eastl::vector<PatternSellCount, eastl::allocator> &sold) const
{
    return 0;
}

// The cursor turns to the side of the wall line the camera sees.
void InteractorModule::WallPainter::AdjustCursorPosition()
{
    SnapPositionToTile(mPos, mSnapPos, (IMSnapType)2);
    if (mAnchor != mSnapPos) {
        if (GetVisibleSideOfWall(CameraManager::GetSingleton()->GetCamera(), mAnchor, mSnapPos, 0)) {
            if (mSnapPos.y > mAnchor.y || (mSnapPos.y == mAnchor.y && mSnapPos.x > mAnchor.x))
                mCursorRotation = kCursorBaseAdditionalRotation;
            else
                mCursorRotation = -kCursorBaseAdditionalRotation;
        } else {
            if (mSnapPos.y > mAnchor.y || (mSnapPos.y == mAnchor.y && mSnapPos.x > mAnchor.x))
                mCursorRotation = -kCursorBaseAdditionalRotation;
            else
                mCursorRotation = kCursorBaseAdditionalRotation;
        }
    }
}

// Papers the line on the side the camera sees and keeps what it cost for undo.
bool InteractorModule::WallPainter::FinalizePaperForLine()
{
    GetFixedWorld()->PrepareWallUndoBuffer(0);
    int side = GetVisibleSideOfWall(CameraManager::GetSingleton()->GetCamera(), mAnchor, mSnapPos, 0);
    bool done = SubmitPaperLine((const EVec2 &)mAnchor, (const EVec2 &)mSnapPos, _globals.GetWallIndex(mTile), side == 0);
    if (done == true) {
        int used = mBudget - mParams.mAvailable >= 0 ? mBudget - mParams.mAvailable : -(mBudget - mParams.mAvailable);
        int cost;
        if (mParams.mTile)
            cost = used * ((const PaperInfo *)mParams.mTile)->mPrice;
        else
            cost = 0;
        mUndo.mType = 0x191;
        mUndo.mFunds = cost;
        gRoomManager->ComputeRooms();
        GetFixedWorld()->ComputeRooms(0);
        _globals.RecalcHouse();
        GetHouse()->ComputeAndStoreLotData();
    }
    return done;
}

// The same with no paper: what comes down is sold.
bool InteractorModule::WallPainter::FinalizeSellPaperForLine()
{
    GetFixedWorld()->PrepareWallUndoBuffer(0);
    int side = GetVisibleSideOfWall(CameraManager::GetSingleton()->GetCamera(), mAnchor, mSnapPos, 0);
    bool done = SubmitPaperLine((const EVec2 &)mAnchor, (const EVec2 &)mSnapPos, 0, side == 0);
    if (done == true) {
        mUndo.mType = 0x190;
        mUndo.mFunds = calc_paper_price(mSold);
        gRoomManager->ComputeRooms();
        GetFixedWorld()->ComputeRooms(0);
        _globals.RecalcHouse();
        GetHouse()->ComputeAndStoreLotData();
    }
    return done;
}

// Undoes the last line, or redoes it, and moves the money.
bool InteractorModule::WallPainter::OnUndoButton()
{
    if (!mUndo.mType)
        return false;
    UndoRedoCommand command = mUndo;
    mUndo.EraseInline();
    switch (command.mType) {
    case 0x191:
        UISimulatorSupport::play_sound(0x75F2DD8E);
        mUndo.mType = 0x190;
        mUndo.mFunds = command.mFunds;
        GetFixedWorld()->UndoWallChanges();
        SetSimulatorFunds(GetSimulatorFunds() + command.mFunds);
        break;
    case 0x190:
        UISimulatorSupport::play_sound(0x87FA0F12);
        mUndo.mType = 0x191;
        mUndo.mFunds = command.mFunds;
        GetFixedWorld()->UndoWallChanges();
        SetSimulatorFunds(GetSimulatorFunds() - command.mFunds);
        break;
    default:
        return false;
    }
    UISimulatorSupport::play_sound(0x2AAFF358);
    CallbackData data;
    NotifyClient(10, data, mParams);
    return true;
}

// Takes the params, opens the player's input session (seven buttons and both sticks), puts the
// cursor on the floor at the camera's target and offers the wallpaper tutorial.
// BUG: it drops a cursor reference where the other tools add one (the Wii does the same).
void InteractorModule::WallPainter::OnStart(const InteractorParams *params)
{
    const InteractorInputManager::ButtonSemantic buttons[] = {
        {5, (InteractorInputManager::InteractorCommand)0},
        {6, (InteractorInputManager::InteractorCommand)4},
        {0x12, (InteractorInputManager::InteractorCommand)0x19},
        {0x13, (InteractorInputManager::InteractorCommand)0x1b},
        {0x18, (InteractorInputManager::InteractorCommand)5},
        {0x19, (InteractorInputManager::InteractorCommand)6},
        {0x1c, (InteractorInputManager::InteractorCommand)2},
    };
    mPlayer = params->mPlayer;
    mFlags = 0;
    const InteractorInputManager::StickSemantic sticks[] = {
        {0, 0, (InteractorInputManager::InteractorCommand)7},
        {0, 1, (InteractorInputManager::InteractorCommand)8},
        {1, 0, (InteractorInputManager::InteractorCommand)0xf},
        {1, 1, (InteractorInputManager::InteractorCommand)0x10},
    };
    InteractorManager::GetInputManager()->OpenSessionInline(mPlayer, this, 7, buttons, 4, sticks, "WallPainter", 100);
    SetCameraFilterInline(mPlayer);
    ESimsCam *camera = CameraManager::GetSingleton()->GetCamera();
    mPos = *camera->GetTarget();
    mPos.z = 0.0f;
    ClampPosToWorld(mPos);
    camera->SetMode((ESimsCam::CameraMode)2);
    mAxis[0] = EVec2(0.0f);
    mAxis[1] = EVec2(0.0f);
    mCursorRotation = 0.0f;
    mCamera = 0;
    mParams = *(const WallPainterParams *)params;
    mTile = (const WallTile *)mParams.mTile;
    mBudget = mParams.mAvailable;
    mWallCount = 0;
    if (mParams.mRemove == 1)
        mFlags |= 8;
    else
        mFlags |= 4;
    InteractorResourceSet *set = InteractorManager::GetVisualizer()->GetInteractorResourceSet(this);
    if (set) {
        set->AddShader(((const PaperInfo *)mTile)->mShaderId);
        if (BlueprintInteractor::m_blueprintMode) {
            ExitBlueprintMode();
            ResetCursor();
        }
        CURTarget::Instance()->DelVisibilityRef(field_0x64, "WallPainter::OnStop");
        SetBaseCursorState(8);
        _gd.mHud->TryCreateTutorialDialog((UISimulatorSupport::TutorialGUIManager::TutorialUnlockIndex)0x32,
                                          "intro_tool_wallpaper_title", "intro_tool_wallpaper", true, true, 0);
    }
}

// The accept command starts a line or ends it, 2 papers the room, 1 stops selling, and 0x1b
// picks up the paper under the cursor. Update acts on the bits these set.
void InteractorModule::WallPainter::OnCommandPressed(InteractorInputManager::InteractorCommand command, float value)
{
    switch (command) {
    case 0:
        if ((mFlags & 0x10) || (mFlags & 1)) {
            mFlags |= 0x20;
        } else if (IsFree()) {
            if (mValid) {
                mFlags |= 3;
                UISimulatorSupport::play_sound(0x374BDCEA);
            } else {
                UISimulatorSupport::play_sound(0x6E2778B7);
            }
        }
        break;
    case 1:
        if (mFlags & 8)
            mFlags = (mFlags & ~1) | 0x2000;
        break;
    case 2:
        if (IsFree() && !(mFlags & 0x10)) {
            if (mFlags & 1)
                mFlags |= 0x400;
            mFlags |= 0x10;
        }
        break;
    case 4:
        mFlags |= 0x40;
        break;
    case 0x19:
        OnUndoButton();
        break;
    case 0x1b:
        if (!(mFlags & 1) && !(mFlags & 0x10) && !(mFlags & 2)) {
            EVec3 hit;
            EInstance *wall = FindClosestWall(hit, false);
            if (wall) {
                const EBound3 *bounds = wall->GetBounds();
                EVec3 start(bounds->mMin);
                SnapPositionToTile(start, start, kSnapCorner);
                EVec3 end(bounds->mMax);
                SnapPositionToTile(end, end, kSnapCorner);
                int side = GetVisibleSideOfWall(CameraManager::GetSingleton()->GetCamera(), start, end, 0);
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
                if (!walls.HasWall(segment))
                    break;
                int pattern = walls.GetPattern(segment, diagonal);
                if (pattern >= (int)_globals.mWallSet->size())
                    break;
                if (!(*_globals.mWallSet)[pattern])
                    break;
                mParams.mRemove = 0;
                mParams.mIndex = pattern;
                mParams.mTile = (CatalogTile *)(*_globals.mWallSet)[pattern];
                mParams.mAvailable = CalculateAvailableItemCount(((const PaperInfo *)mParams.mTile)->mPrice);
                mBudget = mParams.mAvailable;
                mFlags |= 4;
                mFlags &= ~8;
                InteractorResourceSet *set = InteractorManager::GetVisualizer()->GetInteractorResourceSet(this);
                if (set) {
                    set->RemoveShader(((const PaperInfo *)mTile)->mShaderId);
                    mTile = (const WallTile *)mParams.mTile;
                    set->AddShader(((const PaperInfo *)mTile)->mShaderId);
                }
                CallbackData data;
                data.mPicked = &mParams.mTile;
                NotifyClient(9, data, mParams);
                UISimulatorSupport::play_sound(0x89B47036);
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
    }
}

// How many walls of the room under the cursor lack the paper; what they have now goes on the
// sold list. A diagonal wall counts once for each side that faces the room.
void InteractorModule::WallPainter::CountWallsInRoomSelection()
{
    EVec3 pos;
    pos.x = mAnchor.y;
    pos.y = mAnchor.x;
    pos.z = mAnchor.z;
    CTilePt here(pos);
    u16 id = GetRoomIdFromPoint(here);
    cFixedWorld *world = GetFixedWorld();
    RoomManager *rooms = GetRoomManager();
    mWallCount = 0;
    if (!rooms)
        return;
    Room *room = rooms->GetRoom(id);
    if (!room)
        return;
    const eastl::vector<CTilePt, eastl::allocator> &tiles = room->mTiles;
    int paper = _globals.GetWallIndex(mTile);
    mWallCount = _globals.mHouse->mWalls->GetNumWalls(id);
    if (!mWallCount)
        return;
    eastl::vector<CTilePt, eastl::allocator> diagonals(eastl::allocator("EASTL vector"));
    diagonals.reserve(tiles.size());
    for (const CTilePt *tile = tiles.begin(); tile != tiles.end(); ++tile) {
        if (world->HasWalls(*tile)) {
            TileWalls walls = world->GetWall(*tile);
            int sides[2] = {0, 0};
            int count = 0;
            for (int segment = walls.First(); segment; segment = walls.Next(segment)) {
                if (segment == 0x10 || segment == 0x20) {
                    if (eastl::find(diagonals.begin(), diagonals.end(), *tile) != diagonals.end())
                        continue;
                    diagonals.push_back(*tile);
                    Room *first = 0;
                    Room *second = 0;
                    int firstSide;
                    int secondSide;
                    if (rooms->ResolveDiagonal(*tile, &first, &second, &firstSide, &secondSide)) {
                        if (first && first->GetRoomID() == id) {
                            if (firstSide == 3)
                                sides[count++] = 1;
                            else if (firstSide == 1)
                                sides[count++] = 3;
                            else if (firstSide == 4)
                                sides[count++] = 2;
                            else if (firstSide == 2)
                                sides[count++] = 4;
                        }
                        if (second && second != first && second->GetRoomID() == id) {
                            if (secondSide == 3)
                                sides[count++] = 1;
                            else if (secondSide == 1)
                                sides[count++] = 3;
                            else if (secondSide == 4)
                                sides[count++] = 2;
                            else if (secondSide == 2)
                                sides[count++] = 4;
                        }
                    } else if (segment == 0x10) {
                        sides[count++] = 2;
                        sides[count++] = 4;
                    } else {
                        sides[count++] = 3;
                        sides[count++] = 1;
                    }
                } else {
                    sides[0] = sides[1] = 0;
                    count = 1;
                }
                for (int i = 0; i < count; i++) {
                    if (sides[i])
                        sides[i] = TileWalls::RotateDiagonal((TileWalls::DiagonalSideSelector)sides[i], 0);
                    int pattern = walls.GetPattern(segment, sides[i]);
                    if (pattern == paper) {
                        mWallCount--;
                    } else if (IsSellMode()) {
                        if (walls.HasWallNotFence(segment))
                            IncrementSellCountForPattern(pattern, mSold);
                    } else {
                        IncrementSellCountForPattern(pattern, mSold);
                    }
                }
            }
        }
    }
}

// Papers every wall of the room, or takes its paper down in sell mode, and keeps what it cost
// for undo.
bool InteractorModule::WallPainter::FinalizePaperForRoom()
{
    EVec3 pos;
    pos.x = mAnchor.y;
    pos.y = mAnchor.x;
    pos.z = mAnchor.z;
    CTilePt here(pos);
    u16 id = GetRoomIdFromPoint(here);
    cFixedWorld *world = GetFixedWorld();
    RoomManager *rooms = GetRoomManager();
    if (!rooms)
        return false;
    Room *room = rooms->GetRoom(id);
    if (!room)
        return false;
    const eastl::vector<CTilePt, eastl::allocator> &tiles = room->mTiles;
    int paper = _globals.GetWallIndex(mTile);
    bool free = _globals.mEnableFreeItems || mBudget == -1;
    if (!free && mWallCount > mBudget && !(mFlags & 8))
        return false;
    if (!free) {
        if (mFlags & 8)
            mBudget = 0;
        else
            mBudget -= mWallCount;
    }
    world->PrepareWallUndoBuffer(0);
    mUndo.EraseInline();
    for (const CTilePt *it = tiles.begin(); it != tiles.end(); ++it) {
        CTilePt tile(*it);
        if (world->HasWalls(tile)) {
            TileWalls walls = world->GetWall(tile);
            int sides[2] = {0, 0};
            int count = 0;
            for (int segment = walls.First(); segment; segment = walls.Next(segment)) {
                if (segment == 0x10 || segment == 0x20) {
                    CTilePt diagonal(tile);
                    Room *first = 0;
                    Room *second = 0;
                    int firstSide;
                    int secondSide;
                    if (rooms->ResolveDiagonal(diagonal, &first, &second, &firstSide, &secondSide)) {
                        if (first && first->GetRoomID() == id) {
                            if (firstSide == 3)
                                sides[count++] = 1;
                            else if (firstSide == 1)
                                sides[count++] = 3;
                            else if (firstSide == 4)
                                sides[count++] = 2;
                            else if (firstSide == 2)
                                sides[count++] = 4;
                        }
                        if (second && second != first && second->GetRoomID() == id) {
                            if (secondSide == 3)
                                sides[count++] = 1;
                            else if (secondSide == 1)
                                sides[count++] = 3;
                            else if (secondSide == 4)
                                sides[count++] = 2;
                            else if (secondSide == 2)
                                sides[count++] = 4;
                        }
                    } else if (segment == 0x10) {
                        sides[count++] = 2;
                        sides[count++] = 4;
                    } else {
                        sides[count++] = 3;
                        sides[count++] = 1;
                    }
                } else {
                    sides[0] = sides[1] = 0;
                    count = 1;
                }
                for (int i = 0; i < count; i++) {
                    if (sides[i])
                        sides[i] = TileWalls::RotateDiagonal((TileWalls::DiagonalSideSelector)sides[i], 0);
                    cFixedWorld *current = GetFixedWorld();
                    TileWalls papered = current->GetWall(tile);
                    int old = papered.GetPattern(segment, sides[i]);
                    if (old != paper) {
                        papered.SetPattern(paper, segment, sides[i]);
                        current->SetWall(tile, papered);
                        if (old && papered.HasWallNotFence(segment))
                            IncrementSellCountForPattern(old, mSold);
                    }
                }
            }
        }
    }
    if (mFlags & 8) {
        mUndo.mType = 0x190;
        mUndo.mFunds = calc_paper_price(mSold);
    } else {
        int used = mBudget - mParams.mAvailable >= 0 ? mBudget - mParams.mAvailable : -(mBudget - mParams.mAvailable);
        int cost;
        if (mParams.mTile)
            cost = used * ((const PaperInfo *)mParams.mTile)->mPrice;
        else
            cost = 0;
        mUndo.mType = 0x191;
        mUndo.mFunds = cost;
    }
    GetFixedWorld()->ComputeRooms(0);
    _globals.RecalcHouse();
    GetHouse()->ComputeAndStoreLotData();
    return true;
}

#ifdef NON_MATCHING
// 2 of 387 words differ: the game builds the 1 for tile.mLevel in $v0, this in $a2. Tried about
// thirty spellings: the level through an int, s8, const and inline setter, before and after `done`;
// `done` as an expression, a ternary and an int; OutOfBounds through a wrapper and written out;
// the loop as a for; and += through a named tile.
// Papers the line tile by tile on one side, as far as the lot's edge or its last tile. Laying
// takes the rolls from the budget; the paper that was there goes on the sold list.
bool InteractorModule::WallPainter::SubmitPaperLine(const EVec2 &from, const EVec2 &to, int pattern, int side)
{
    CTilePt start;
    CTilePt end;
    int paper = _globals.GetWallIndex(mTile);
    bool laying = (mFlags & 4) != 0;
    ConvertVertsToTiles(ToEVec3(from), ToEVec3(to), start, end);
    ForcePointDir(start, end);
    int direction = CTilePt::GetTileDirection(start, end);
    if (direction == 8)
        return false;
    int segment = TileWalls::DirToWallSeg(direction);
    CTilePt tile(start);
    CTilePt last(end);
    int diagonal = 0;
    EorGetAdjacentTile(segment, side, diagonal, tile, last);
    if ((mFlags & 4) && mBudget != -1 && mWallCount > mBudget && !_globals.mEnableFreeItems)
        return false;
    if (mBudget != -1 && laying == true)
        mBudget -= mWallCount;
    cFixedWorld *world = GetFixedWorld();
    int steps = 0;
    bool done = false;
    while (!done) {
        TileWalls walls = world->GetWall(tile);
        if (walls.HasWall(segment) && world->MayEditTile(tile)) {
            int old = walls.GetPattern(segment, 0);
            if (laying) {
                if (old != paper && old)
                    IncrementSellCountForPattern(old, mSold);
            } else if (old) {
                IncrementSellCountForPattern(old, mSold);
            }
            walls.SetPattern(pattern, segment, diagonal);
            world->SetWall(tile, walls);
        }
        tile = tile + CTilePt::sDirections[direction];
        tile.mLevel = 1;
        done = false;
        if (world->OutOfBounds(tile) || tile == last)
            done = true;
        steps++;
        if (steps >= world->GetMaxSize())
            break;
    }
    GetHouse()->ComputeAndStoreLotData();
    return true;
}
#endif

// The library functions. fabsf is GCC's builtin, one abs.s; the other two are calls.
extern "C" {
float fabsf(float);
float cosf(float);
float sinf(float);
}

void InteractorModule::WallPainter::SaveInHoldPos(const EVec3 &pos)
{
    if (!(mFlags & 0x1000)) {
        mHoldPos = pos;
        mFlags |= 0x1000;
    }
}
void InteractorModule::WallPainter::RestoreFromHoldPos(EVec3 &pos)
{
    if (mFlags & 0x1000) {
        pos = mHoldPos;
        mFlags &= ~0x1000;
    } else {
        pos = EVec3(0.0f);
    }
}

inline void InteractorModule::WallPainter::HandleSwapRequest()
{
    mFlags = 0;
    UISimulatorSupport::play_sound(0x64AC15);
    CommitTransaction(5);
}
inline void InteractorModule::WallPainter::HandleExitRequest()
{
    if (mFlags & 1) {
        UISimulatorSupport::play_sound(0x2AAFF358);
        mFlags &= ~0x41;
    } else {
        mFlags &= ~0x40;
        OnCommandPressed((InteractorInputManager::InteractorCommand)0x18, 0.0f);
    }
}

#ifdef NON_MATCHING
// 180 of 420 words differ, from register choice in the loop. GCC joins the two constants 1 there
// (the new sold entry's count and the tile's level) and keeps the joined one in a saved register;
// the game keeps the direction's offset there and builds each 1 where it is used. With the count
// written as `found = true; entry.mCount = found;` in IncrementSellCountForPattern only 13 of 419
// differ: that count's register, a scratch register of the entry's copy, and the registers of
// `valid = 1` after the three float tests. Tried for the constants: a constructor, an initialiser,
// an s8 and an int setter, a local, 0 and then ++; for the bounds test: int and bool wrappers; for
// `valid`: int and bool.
void InteractorModule::WallPainter::ValidateWallSegment()
{
    int valid = 0;
    mSold.clear();
    mWallCount = 0;
    if (mFlags & 0x10) {
        CountWallsInRoomSelection();
        if (mWallCount) {
            if (IsSellMode())
                valid = 1;
            else if (mWallCount <= mBudget || mBudget == -1)
                valid = 1;
        }
    } else {
        EVec3 direction;
        EVec3 from(mAnchor);
        EVec3 to(mSnapPos);
        int side = GetVisibleSideOfWall(mCamera, from, to, 0) == 0;
        direction = to - from;
        direction.z = 0.0f;
        NormalizeOnGround(direction);
        f32 skew = fabsf(fabsf(direction.x) - fabsf(direction.y));
        if (direction.x == 0.0f || direction.y == 0.0f || skew < 0.001f)
            valid = 1;
        if (valid == 1) {
            TileWalls walls;
            cFixedWorld *world = GetFixedWorld();
            if (to != from) {
                CTilePt tile;
                CTilePt last;
                ConvertVertsToTiles(from, to, tile, last);
                ForcePointDir(tile, last);
                int way = CTilePt::GetTileDirection(tile, last);
                if (way != 8) {
                    int segment = TileWalls::DirToWallSeg(way);
                    int diagonal = 0;
                    EorGetAdjacentTile(segment, side, diagonal, tile, last);
                    while (!world->OutOfBounds(tile) && !(tile == last)) {
                        walls = world->GetWall(tile);
                        if (walls.HasWallNotFence(segment)) {
                            int paper = _globals.GetWallIndex(mTile);
                            int old = walls.GetPattern(segment, diagonal);
                            if (mFlags & 4) {
                                if (old != paper)
                                    mWallCount++;
                            } else if (mFlags & 8) {
                                if (old) {
                                    IncrementSellCountForPattern(old, mSold);
                                    mWallCount++;
                                }
                            }
                        }
                        if ((mFlags & 4) && mBudget != -1 && mWallCount > mBudget) {
                            valid = 0;
                            break;
                        }
                        tile += CTilePt::sDirections[way];
                        tile.mLevel = 1;
                    }
                    if (!mWallCount)
                        valid = 0;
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
#endif

void InteractorModule::WallPainter::Update(float seconds)
{
    mSold.clear();
    RayManipulator::Update(seconds);
    UpdateStickState();
    mCursorRotation = 0.0f;
    EVec3 near;
    EInstance *wall = FindClosestWall(near, false);
    if (wall) {
        mValid = 1;
        mPos = GetWallCorner(wall, near);
    } else {
        mValid = 0;
    }
    int highlight = 0;
    if (IsRoomPreview())
        highlight = 1;
    else if (IsAnchored() && IsValidWallSegment())
        highlight = 1;
    else if (wall)
        highlight = 1;
    CURTarget::Instance()->SetCursorHighlight(highlight);
    if (mFlags & 1) {
        EVec3 end(mPos);
        f32 length = Mag(mAnchor - mPos);
        EVec3 point(0.0f);
        if (length > 1.0f) {
            f32 nearest = 3.4028235e38f;
            TileWalls walls;
            cFixedWorld *world = GetFixedWorld();
            for (int i = 0; i < 360; i += 45) {
                f32 angle = i * 0.017453294f;
                point.x = mAnchor.x + cosf(angle) * length;
                point.y = mAnchor.y + sinf(angle) * length;
                f32 distance = Mag(mPos - point);
                if (distance < nearest) {
                    walls = world->GetWall(CTilePt(point.y, point.x, 0));
                    if (walls.HasWall()) {
                        end = point;
                        nearest = distance;
                    }
                }
            }
        }
        SnapPositionToTile(end, mPos, kSnapCorner);
    }
    if (mValid || (mFlags & 0x10) || (mFlags & 2) || (mFlags & 1))
        mAnchorDrawingOn = 1;
    else
        mAnchorDrawingOn = 0;
    if (mFlags & 0x400) {
        SaveInHoldPos(mAnchor);
        mFlags &= ~0x400;
    } else if (mFlags & 0x800) {
        RestoreFromHoldPos(mAnchor);
        mAnchorDrawPos = mAnchor;
        mFlags &= ~0x800;
    }
    if (mFlags & 0x10) {
        SnapPositionToTile(mPos, mSnapPos, kSnapCenter);
        SetAnchorPoint(mSnapPos);
        SetAnchorPointDrawPos(mSnapPos);
        ValidateWallSegment();
    } else {
        if (mFlags & 2) {
            SnapPositionToTile(mPos, mSnapPos, kSnapCorner);
            SetAnchorPoint(mSnapPos);
            SetAnchorPointDrawPos(mSnapPos);
            mFlags &= ~2;
        }
        ClampPosToWorld(mPos);
        if (mFlags & 1) {
            AdjustCursorPosition();
            ValidateWallSegment();
        } else {
            SnapPositionToTile(mPos, mSnapPos, kSnapCorner);
            SetAnchorPoint(mSnapPos);
            SetAnchorPointDrawPos(mSnapPos);
            mWallCount = 0;
        }
    }
    if (mFlags & 0x20)
        HandleFinalizeRequest();
    if (mFlags & 0x2000)
        HandleSwapRequest();
    if (mFlags & 4)
        SendBuildItemCountChangeEvent(mWallCount);
    else
        SendBuildItemCountChangeEvent(mBudget + mWallCount);
    if (mFlags & 0x40)
        HandleExitRequest();
}

namespace InteractorModule {

// Tells the panel what was laid and what came down, and starts counting again.
void WallPainter::CommitTransaction(int state)
{
    CallbackData data;
    data.field_0xc = mParams.mIndex;
    if (mBudget == -1)
        data.mCount = 0;
    else
        data.mCount = mBudget - mParams.mAvailable;
    data.mSold.reserve(mSold.size());
    for (int i = 0; i < (int)mSold.size(); i++) {
        PatternSellCount sold;
        sold.mPattern = mSold[i].mPattern;
        sold.mCount = mSold[i].mCount;
        data.mSold.push_back(sold);
    }
    mSold.clear();
    NotifyClient(state, data, mParams);
    mWallCount = 0;
    mParams.mAvailable = mBudget;
    data.mSold.clear();
}

void WallPainter::HandleFinalizeRequest()
{
    mSold.clear();
    bool done = false;
    if (IsValidWallSegment()) {
        if (mFlags & 0x10)
            done = FinalizePaperForRoom();
        else if (mFlags & 4)
            done = FinalizePaperForLine();
        else if (mFlags & 8)
            done = FinalizeSellPaperForLine();
    }
    mFlags &= ~0x30;
    if (done) {
        mAnchor = mPos;
        mFlags &= ~0x1001;
        CommitTransaction(0);
    } else {
        UISimulatorSupport::play_sound(0x6E2778B7);
    }
}

void WallPainter::SendBuildItemCountChangeEvent(int count)
{
    CallbackData data;
    data.mCount = count;
    data.mSold = mSold;
    data.mArmed = false;
    if (IsAnchored() || IsRoomPreview())
        data.mArmed = true;
    NotifyClient(6, data, mParams);
}

}
