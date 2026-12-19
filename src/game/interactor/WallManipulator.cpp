#include "game/interactor/WallManipulator.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/InteractorManager.h"
#include "common/EGlobal.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/ui/core/CURTarget.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

// Wii: EIWallPart, one drawn piece of a wall.
class EIWallPart {
public:
    u8 pad_0x0[0x410];
    int mForceFadeOff;       // 0x410

    void SetForceFadeOff(bool on) { mForceFadeOff = on; }
};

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

bool InteractorModule::WallManipulator::CanChangeTileAdd(const CTilePt &tile, int segment)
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
// 2 of 65 words differ: the game tests the second flag with bnez/beqz, this with a compare to 1.
// Tried thirteen spellings: no `== true`, else-if, a bool local, shift-and-test inlines that
// return int and bool, `|=`, and a ternary. All the others are 9 words or more.
void InteractorModule::WallManipulator::SendBuildItemCountChangeEvent(int count)
{
    CallbackData data;
    data.mCount = count;
    data.mSold = mSold;
    data.mArmed = false;
    if (IsAnchored() == true || IsRoomPreview() == true)
        data.mArmed = true;
    NotifyClient(6, data, mParams);
    mSold.clear();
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
