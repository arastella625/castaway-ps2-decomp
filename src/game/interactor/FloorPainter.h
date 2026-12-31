#ifndef GAME_INTERACTOR_FLOORPAINTER_H
#define GAME_INTERACTOR_FLOORPAINTER_H

#pragma interface

#include "common/EGlobal.h"
#include "game/interactor/RayManipulator.h"
#include "game/simulator/core/FixedWorld.h"

class FloorTile;
class Room;

namespace InteractorModule {

// Wii: FloorPainter, the floor-tile tool. PS2 vtable 0x4B1338.
// What FloorPainter +0x1C0 points to: OnStart adds its shader and OnStop removes it. The Wii
// code shows only the id at +0xC; the name is ours.
struct FloorPaintShader {
    int mPrice;              // 0x00  a tile's, PaintFloor's undo cost
    u32 pad_0x4[2];
    u32 mShaderId;           // 0x0c
    u32 pad_0x10;
    u8 mCounted;             // 0x14  RemoveFloorTile counts the floor taken up only when set. Name ours
};

class FloorPainter : public RayManipulator {
public:
    // Wii: FloorPainterParams, what OnStart gets. PS2 vtable 0x4B1418.
    class FloorPainterParams : public InteractorParams {
    public:
        FloorPaintShader *mShader; // 0x14
        int field_0x18;      // 0x18  the FloorPattern PaintFloor lays (PCTTarget sets it)
        int mCount;          // 0x1c  tiles to start with; OnStart copies it to mBudget
        eastl::vector<InvStock, eastl::allocator> *mStock; // 0x20
        int mPlaceMode;      // 0x24  0 removes tiles (IsInRemoveMode)

        FloorPainterParams(); // 0x176738
    };

    // Wii: FloorPainter::CallbackData. PS2 vtable 0x4B1430.
    class CallbackData : public Interactor::CallbackData {
    public:
        int mRemoveMode;     // 0x0c
        int mArmed;          // 0x10
        int mCount;          // 0x14
        eastl::vector<InvStock, eastl::allocator> *mStock; // 0x18
        FloorPaintShader **mPicked; // 0x1c  only state 9 sets it: the floor taken from the lot. Name ours
    };

    u8 mState;               // 0x18c  Wii +0x1A1, flag bits: 0 anchor, 1 fill (Wii IsInAnchorState,
                             //        IsInFillState)
                             //        The rest, by what sets and reads them: 2 placing, 3 removing,
                             //        4 a stroke being laid, 5 invalid (Wii IsInInvalidState), 6 the
                             //        stick was already off centre, 7 the cursor moves a whole tile
    EVec3 mAnchor;           // 0x190  Wii +0x1A4, where the rectangle starts
    u8 pad_0x19c[0xc];
    int mBudget;             // 0x1a8  tiles left
    FloorPainterParams mParams; // 0x1ac  Wii +0x1C0; OnStart copies it
    eastl::vector<InvStock, eastl::allocator> mOwnStock; // 0x1d4  the params' mStock when they have none
    FloorTile **mTiles;      // 0x1e4  Wii +0x1F8; one per floor in the floor set, OnCreate
    int mHitPointValid;      // 0x1e8  Update stores CurrentHitPointisValid here. Name ours
    UndoRedoCommand mUndo;   // 0x1ec  Wii +0x200

    // Wii's names, inlined in PCTTarget::get_interactor_state.
    // The byte goes through a u32 first: CurrentSelectionIsValid tests both bits off one 32-bit
    // shift, where testing the field itself gives a 64-bit one.
    bool IsInAnchorState() const
    {
        u32 state = mState;
        return state & 1;
    }
    bool IsInFillState() const
    {
        u32 state = mState;
        return (state >> 1) & 1;
    }
    bool IsInBuildState() const
    {
        u32 state = mState;
        return (state >> 2) & 1;
    }
    bool IsInRemoveState() const
    {
        u32 state = mState;
        return (state >> 3) & 1;
    }
    // Wii's names from here, inlined too.
    bool IsInFreeState() const { return mState == 0; }
    bool IsInInvalidState() const
    {
        u32 state = mState;
        return (state >> 5) & 1;
    }
    // Wii's name: the floor in hand, copied whole. The struct's name is ours.
    struct SelectedFloor {
        FloorPaintShader *mShader;
        int mPattern;
    };
    SelectedFloor &GetSelectedFloorData() { return (SelectedFloor &)mParams.mShader; }
    // A stick that has just left the centre moves the cursor a whole tile once.
    void UpdateStickState()
    {
        if (mAxis[0].x != 0.0f || mAxis[0].y != 0.0f) {
            if (mState & 0x40)
                mState &= 0x7f;
            else
                mState |= 0xc0;
        } else {
            mState &= 0x3f;
        }
    }
    void SendSuccessEvent(int count)
    {
        CallbackData data;
        data.mRemoveMode = IsInRemoveMode();
        data.mArmed = 0;
        data.mCount = count;
        data.mStock = mParams.mStock;
        NotifyClient(0, data, mParams);
    }
    void UpdateStockChangesInline(int *used, int count)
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
    void HandleActionCmdInRemoveMode(); // 0x14D340
    void HandleActionCmdInPlaceMode();  // 0x14D578

    static int CalculateAvailableItemCount(int price); // 0x176768
    static int CalculateAvailableItemCountInline(int price)
    {
        if (!_globals.mEnableFreeItems) {
            int funds = GetSimulatorFunds();
            if (price)
                return funds / price;
        }
        return 0x7fffffff;
    }
    void SendBuildItemCountChangeEvent(int count); // 0x1769F8
    bool IsInRemoveMode(); // 0x176A88
    bool IsInRemoveModeInline() { return mParams.mPlaceMode == 0; }
    bool IsArmed();        // 0x176A98
    void UpdateStockChanges(int *used, int count); // 0x176AA8
    void GetSelectedRectPoints(int &top, int &left, int &bottom, int &right); // 0x176CC8
    void GetSelectedRectPointsInline(int &top, int &left, int &bottom, int &right)
    {
        top = (int)(mAnchor.y <? mSnapPos.y);
        left = (int)(mAnchor.x <? mSnapPos.x);
        bottom = (int)(mAnchor.y >? mSnapPos.y);
        right = (int)(mAnchor.x >? mSnapPos.x);
    }
    void SwapTools();      // 0x176E60
    // Wii's names.
    bool IsValidFloorPlacement(const CTilePt &tile, FloorPattern floor); // 0x14DEA0
    int SetFloorTile(const CTilePt *tile, FloorPattern floor, int *used); // 0x14DF88
    int OnUndoButton();    // 0x14EED0
    void RemoveFloorTile(const CTilePt *tile, int *used); // 0x14E2D0
    int PaintFloor(int *used); // 0x14E4B0
    int RemoveFloor(int *used); // 0x14E650
    // The same for a tile of a room: only the sides of a diagonal wall that face into the room.
    int SetFloorTile(const CTilePt &tile, FloorPattern floor, Room *room, int *used); // 0x14E118
    int PaintRoom(int *used);  // 0x14E860
    int RemoveRoom(int *used); // 0x14EA30
    bool CurrentSelectionIsValid(int &count); // 0x14EC50
    // Wii's name, inlined on PS2.
    bool IsInPlaceMode() { return mParams.mPlaceMode != 0; }
    // Wii: the sides are DiagonalSideSelectors, 0 when the tile has no diagonal wall.
    void CheckDiagForRoomContainment(Room *room, const CTilePt &tile, TileWalls &walls, int &west,
                                     int &east); // 0x176D20

    FloorPainter(); // 0x14C7E8
    virtual ~FloorPainter();  // 0x1767C8
    virtual void OnCreate();
    virtual void OnDestroy();
    virtual void OnStart(const InteractorParams *params);
    virtual void OnStop();
    virtual void Update(float seconds);
    virtual void OnCommandPressed(InteractorInputManager::InteractorCommand command, float value);
    virtual void OnCommandReleased(InteractorInputManager::InteractorCommand command);
    virtual void OnCommandUpdate(InteractorInputManager::InteractorCommand command, float value);
    virtual void OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value);
    virtual void PreDraw(InteractorVisualizer &visualizer);
    virtual void Draw(InteractorVisualizer &visualizer);
};

}

#endif
