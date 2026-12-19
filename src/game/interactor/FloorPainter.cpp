// The game calls CTilePt's copies here (PaintFloor).
#define CTILEPT_DECLARE_ONLY
#include "game/interactor/FloorPainter.h"
#include "game/simulator/core/ObjectIterator.h"
#include "game/simulator/core/cXObject.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/interactor/InteractorInputManager.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Lot.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/EIFloor.h"
#include "game/GameData.h"
#include "common/EGlobal.h"
#include "common/Vector.h"

// Wii: GetSingleton()->GetVisualizer()->DestroyResources(*this). Here both calls stay out of
// line, unlike the other interactors' (the Wii unity file has this code before them).
void InteractorModule::FloorPainter::OnDestroy()
{
    InteractorManager::GetVisualizerOutOfLine()->DestroyResources(*this);
    delete[] mTiles;
    mTiles = 0;
}

// One tile slot per floor in the floor set; OnDestroy frees them.
void InteractorModule::FloorPainter::OnCreate()
{
    InteractorManager::GetVisualizerOutOfLine()->CreateResources(*this);
    mExtents.x = 1.0f;
    mExtents.y = 0.1f;
    mTiles = new FloorTile *[_globals.mFloorSet->size()];
}

// The Wii body, with the input manager, the session close and the camera filter as real
// calls, unlike WallManipulator::OnStop.
void InteractorModule::FloorPainter::OnStop()
{
    if (GetFixedWorld())
        GetFixedWorld()->DestroyFloorUndoBuffer();
    if (BlueprintInteractor::m_blueprintMode)
        SetBlueprintModeInteractorChanging();
    ClearCameraFilter(mPlayer);
    InteractorManager::GetInputManagerOutOfLine()->CloseSessionOutOfLine(mPlayer);
    InteractorResourceSet *set = InteractorManager::GetVisualizerOutOfLine()->GetInteractorResourceSet(this);
    if (set) {
        set->RemoveShader(mParams.mShader->mShaderId);
        CURTarget::Instance()->DelVisibilityRef(field_0x64, "FloorPainter::OnStop");
    }
}

void InteractorModule::FloorPainter::PreDraw(InteractorVisualizer &visualizer)
{
    visualizer.PreDraw(*this);
}

void InteractorModule::FloorPainter::Draw(InteractorVisualizer &visualizer)
{
    visualizer.Draw(*this);
}

// The Wii build also takes commands 0x1D and 0x1E.
void InteractorModule::FloorPainter::OnCommandUpdate(InteractorInputManager::InteractorCommand command, float value)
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

// In blueprint mode the direction commands move the cursor twenty units a repeat.
void InteractorModule::FloorPainter::OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value)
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

InteractorModule::FloorPainter::FloorPainterParams::FloorPainterParams()
{
    field_0x0 = 6;
    mCount = 0;
    mStock = 0;
    mPlaceMode = 0;
    mShader = 0;
    field_0x18 = 0;
}

// How many tiles the household can pay for; without a limit with the free-build cheat on.
int InteractorModule::FloorPainter::CalculateAvailableItemCount(int price)
{
    if (!_globals.mEnableFreeItems) {
        int funds = GetSimulatorFunds();
        if (price)
            return funds / price;
    }
    return 0x7fffffff;
}

void InteractorModule::FloorPainter::SendBuildItemCountChangeEvent(int count)
{
    CallbackData data;
    data.mRemoveMode = IsInRemoveMode();
    data.mArmed = IsArmed();
    data.mCount = count;
    data.mStock = mParams.mStock;
    NotifyClient(6, data, mParams);
}

bool InteractorModule::FloorPainter::IsInRemoveMode()
{
    return mParams.mPlaceMode == 0;
}

bool InteractorModule::FloorPainter::IsArmed()
{
    return (mState & 3) != 0;
}

// The tiles taken up go on the stock list, one entry per floor pattern.
void InteractorModule::FloorPainter::UpdateStockChanges(int *used, int count)
{
    for (int i = 0; i < count; i++) {
        if (used[i] > 0) {
            InvStock stock;
            stock.mIndex = i;
            stock.mCount = used[i];
            if (mParams.mStock)
                mParams.mStock->push_back(stock);
        }
    }
}

// Which sides of a diagonal wall face into the room: the tile to the west in the room gives
// side 1 or 2, the one to the east side 3 or 4, by the wall's direction (segment 0x10).
void InteractorModule::FloorPainter::CheckDiagForRoomContainment(Room *room, const CTilePt &tile, TileWalls &walls,
                                                                 int &west, int &east)
{
    west = 0;
    east = 0;
    if (walls.HasDiagonal()) {
        int inWest;
        {
            CTilePt next(tile.GetXOutOfLine() - 1, tile.GetYOutOfLine(), 1);
            inWest = room->IsTileInRoom(next);
        }
        int inEast;
        {
            CTilePt next(tile.GetXOutOfLine() + 1, tile.GetYOutOfLine(), 1);
            inEast = room->IsTileInRoom(next);
        }
        if (inWest) {
            if (walls.HasWall(0x10))
                west = 2;
            else
                west = 1;
        }
        if (inEast) {
            if (walls.HasWall(0x10))
                east = 4;
            else
                east = 3;
        }
    }
}

void InteractorModule::FloorPainter::GetSelectedRectPoints(int &top, int &left, int &bottom, int &right)
{
    GetSelectedRectPointsInline(top, left, bottom, right);
}

// Asks the client for the other tool.
void InteractorModule::FloorPainter::SwapTools()
{
    CallbackData data;
    data.mRemoveMode = IsInRemoveModeInline();
    data.mStock = mParams.mStock;
    NotifyClient(5, data, mParams);
    UISimulatorSupport::play_sound(0x64AC15);
}

// Letting go of the first command ends a fill: the stock list is emptied.
void InteractorModule::FloorPainter::OnCommandReleased(InteractorInputManager::InteractorCommand command)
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
        if ((mState >> 1) & 1) {
            mState = 0;
            if (mParams.mStock)
                mParams.mStock->clear();
        }
        break;
    }
}

InteractorModule::FloorPainter::~FloorPainter()
{
    if (GetFixedWorld())
        GetFixedWorld()->DestroyFloorUndoBuffer();
}

void InteractorModule::FloorPainter::OnStart(const InteractorParams *params)
{
    mUndo.Erase();
    mParams = *(const FloorPainterParams *)params;
    if (!mParams.mStock)
        mParams.mStock = &mOwnStock;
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
    };
    const InteractorInputManager::StickSemantic sticks[] = {
        {0, 0, (InteractorInputManager::InteractorCommand)7},
        {0, 1, (InteractorInputManager::InteractorCommand)8},
        {1, 0, (InteractorInputManager::InteractorCommand)0xf},
        {1, 1, (InteractorInputManager::InteractorCommand)0x10},
    };
    mPlayer = mParams.mPlayer;
    InteractorManager::GetInputManagerOutOfLine()->OpenSession(mPlayer, this, 12, buttons, 4, sticks,
                                                               "FloorPainter", 100);
    SetCameraFilter(mPlayer);
    ESimsCam *camera = CameraManager::GetSingleton()->GetCamera();
    mPos = *camera->GetTarget();
    ClampPosToWorld(mPos);
    camera->SetMode((ESimsCam::CameraMode)2);
    mAxis[0] = EVec2(0.0f);
    mAxis[1] = EVec2(0.0f);
    mCamera = 0;
    mBudget = mParams.mCount;
    InteractorResourceSet *set = InteractorManager::GetVisualizerOutOfLine()->GetInteractorResourceSet(this);
    if (set) {
        set->AddShader(mParams.mShader->mShaderId);
        mState = 0;
        CURTarget::Instance()->AddVisibilityRef(field_0x64, "FloorPainter::OnStart");
        if (BlueprintInteractor::m_blueprintMode)
            CheckAndReapplyBlueprintMode();
        SetBaseCursorStateOutOfLine(6);
        _gd.mHud->TryCreateTutorialDialog((UISimulatorSupport::TutorialGUIManager::TutorialUnlockIndex)0x29,
                                          "intro_tool_floors_title", "intro_tool_floors", true, true, 0);
    }
}

#ifdef NON_MATCHING
// 2 of 57 words differ: the loop's first test loads into v1 and the game's into v0. Tried:
// finished() and `*it` loops, the value as int, s16 and unsigned, and int and bool returns;
// round 12: `if (!floor) return 1;` first, a while loop, a cXObject local (25 words) and a
// result variable, with CTilePt's copies out of line as the game has them.
// A tile takes a floor when its flags have bit 0 and not bit 5 and every object on it has bit 0
// of data 0x2A. Taking the floor up is always allowed.
bool InteractorModule::FloorPainter::IsValidFloorPlacement(const CTilePt &tile, FloorPattern floor)
{
    bool blocked = (GetFixedWorld()->GetFlags(tile) & 0x21) != 1;
    if (blocked)
        return 0;
    if (floor) {
        for (ObjectIterator it(tile, ObjectIterator::kAll); *it; ++it) {
            int data = (*it)->GetData(0x2a);
            bool blocked = !(data & 1);
            if (blocked)
                return 0;
        }
    }
    return 1;
}
#endif

// Lays the pattern over the rectangle and counts the tiles that changed. If the floors can't be
// built the change is undone, a sound plays and nothing counts; otherwise the redo (0xc9) keeps
// what the tiles cost.
int InteractorModule::FloorPainter::PaintFloor(int *used)
{
    mUndo.Erase();
    GetFixedWorld()->PrepareFloorUndoBuffer();
    int top;
    int left;
    int bottom;
    int right;
    GetSelectedRectPointsInline(top, left, bottom, right);
    CTilePt tile;
    FloorPattern floor = (FloorPattern)mParams.field_0x18;
    int count = 0;
    for (int x = top; x <= bottom; x++) {
        for (int y = left; y <= right; y++) {
            tile.Set(x, y, 1);
            if (SetFloorTile(&tile, floor, used))
                count++;
        }
    }
    if (EIFloor::TestCreateFloors()) {
        GetFixedWorld()->CommitFloorChanges();
        int cost = 0;
        if (mParams.mShader)
            cost = count * mParams.mShader->mPrice;
        mUndo.mFunds = cost;
        mUndo.mType = 0xc9;
    } else {
        GetFixedWorld()->UndoFloorChanges();
        UISimulatorSupport::play_sound(0x6E2778B7);
        count = 0;
    }
    return count;
}

// Takes one tile's floor up, both sides of a diagonal wall, and counts each floor that is set
// to be counted.
void InteractorModule::FloorPainter::RemoveFloorTile(const CTilePt *tile, int *used)
{
    if (IsValidFloorPlacement(*tile, (FloorPattern)0)) {
        cFixedWorld *world = GetFixedWorld();
        TileWalls walls = world->GetWall(*tile);
        if (!walls.HasDiagonal()) {
            int old = world->GetFloor(*tile);
            if (((const FloorPaintShader *)(*_globals.mFloorSet)[old])->mCounted) {
                used[old]++;
                world->SetFloor(*tile, (FloorPattern)0);
            }
        } else {
            int first;
            int second;
            if (walls.HasWall(0x20)) {
                second = 1;
                first = 3;
            } else {
                walls.HasWall(0x10);
                second = 2;
                first = 4;
            }
            int changed = 0;
            VECTOR<FloorTile *> floors = *_globals.mFloorSet;
            int old = walls.GetFloorValue(first);
            if (((const FloorPaintShader *)floors[old])->mCounted) {
                used[old]++;
                walls.SetFloorValue(0, first);
                changed = 1;
            }
            old = walls.GetFloorValue(second);
            if (((const FloorPaintShader *)floors[old])->mCounted) {
                used[old]++;
                walls.SetFloorValue(0, second);
                changed = 1;
            }
            if (changed) {
                world->SetWall(*tile, walls);
                world->SetFloor(*tile, (FloorPattern)0xff);
            }
        }
    }
}

// Takes the floor up from the rectangle. When the floors can be built, the undo (0xc8) keeps
// what the tiles taken up were worth: each floor set entry's price times how many came up.
int InteractorModule::FloorPainter::RemoveFloor(int *used)
{
    mUndo.Erase();
    GetFixedWorld()->PrepareFloorUndoBuffer();
    int top;
    int left;
    int bottom;
    int right;
    GetSelectedRectPointsInline(top, left, bottom, right);
    CTilePt tile;
    for (int x = top; x <= bottom; x++) {
        for (int y = left; y <= right; y++) {
            tile.Set(x, y, 1);
            RemoveFloorTile(&tile, used);
        }
    }
    if (EIFloor::TestCreateFloors()) {
        if (mParams.field_0x18)
            UISimulatorSupport::play_sound(0x80E1A9CD);
        else
            UISimulatorSupport::play_sound(0x66DEDE72);
        GetFixedWorld()->CommitFloorChanges();
        int funds = 0;
        // The floor set's entries are what mParams.mShader points to (PCTTarget).
        VECTOR<FloorTile *> floors = *_globals.mFloorSet;
        int count = floors.size();
        for (int i = 0; i < count; i++) {
            if (floors[i])
                funds += used[i] * ((const FloorPaintShader *)floors[i])->mPrice;
        }
        mUndo.mFunds = funds;
        mUndo.mType = 0xc8;
    } else {
        GetFixedWorld()->UndoFloorChanges();
        UISimulatorSupport::play_sound(0x6E2778B7);
        return 0;
    }
    return 1;
}

// Lays one tile and counts the pattern it replaces. A tile with a diagonal wall has a floor on
// each side of it, kept with the wall.
int InteractorModule::FloorPainter::SetFloorTile(const CTilePt *tile, FloorPattern floor, int *used)
{
    int changed = 0;
    if (IsValidFloorPlacement(*tile, floor)) {
        cFixedWorld *world = GetFixedWorld();
        TileWalls walls = world->GetWall(*tile);
        if (!walls.HasDiagonal()) {
            FloorPattern old = world->SetFloor(*tile, floor);
            if (old != floor) {
                if (old)
                    used[old]++;
                changed = 1;
            }
        } else {
            int first;
            int second;
            if (walls.HasWall(0x20)) {
                second = 1;
                first = 3;
            } else {
                walls.HasWall(0x10);
                first = 4;
                second = 2;
            }
            int old = walls.SetFloorValue(floor, first);
            if (old != floor) {
                if (old)
                    used[old]++;
                changed = 1;
            }
            old = walls.SetFloorValue(floor, second);
            if (old != floor) {
                if (old)
                    used[old]++;
                changed = 1;
            }
            world->SetWall(*tile, walls);
            world->SetFloor(*tile, (FloorPattern)0xff);
        }
    }
    return changed;
}

// Undoes the last stroke, or redoes it: the world keeps the other floor, and the money moves.
int InteractorModule::FloorPainter::OnUndoButton()
{
    if (!mUndo.mType)
        return 0;
    UndoRedoCommand command = mUndo;
    mUndo.Erase();
    switch (command.mType) {
    case 0xc9:
        mUndo.mType = 0xc8;
        mUndo.mFunds = command.mFunds;
        GetFixedWorld()->UndoFloorChanges();
        GetFixedWorld()->CommitFloorChanges();
        SetSimulatorFunds(GetSimulatorFunds() + command.mFunds);
        UISimulatorSupport::play_sound(0x590D3A50);
        break;
    case 0xc8:
        mUndo.mType = 0xc9;
        mUndo.mFunds = command.mFunds;
        GetFixedWorld()->UndoFloorChanges();
        GetFixedWorld()->CommitFloorChanges();
        SetSimulatorFunds(GetSimulatorFunds() - command.mFunds);
        UISimulatorSupport::play_sound(0xF0FF6936);
        break;
    }
    UISimulatorSupport::play_sound(0x2AAFF358);
    CallbackData data;
    NotifyClient(10, data, mParams);
    return 1;
}
