#include "game/interactor/WallPainter.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/ui/core/CURTarget.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/interactor/CameraManager.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "common/EGlobal.h"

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
