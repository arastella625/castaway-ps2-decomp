#include "game/interactor/FloorPainter.h"
#include "game/simulator/core/ObjectIterator.h"
#include "game/simulator/core/cXObject.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/interactor/InteractorInputManager.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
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

void InteractorModule::FloorPainter::GetSelectedRectPoints(int &top, int &left, int &bottom, int &right)
{
    top = (int)(mAnchor.y <? mSnapPos.y);
    left = (int)(mAnchor.x <? mSnapPos.x);
    bottom = (int)(mAnchor.y >? mSnapPos.y);
    right = (int)(mAnchor.x >? mSnapPos.x);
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
// 2 of 57 words differ: the loop's test loads into v1 and the game's into v0. Tried: finished()
// and `*it` loops, the value as int, s16 and unsigned, and int and bool returns.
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
