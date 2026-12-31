#ifndef GAME_INTERACTOR_WALLMANIPULATOR_H
#define GAME_INTERACTOR_WALLMANIPULATOR_H

#pragma interface

#include "common/EASTLVector.h"
#include "game/interactor/RayManipulator.h"
#include "game/ui/core/HelpDialog.h"

struct FenceData;
class EIWallPart;
class CWallArray;
class TileWalls;
namespace UISimulatorSupport { class FireMarshall; }

namespace InteractorModule {

// Wii: WallData, the fence a wall is built from and its style. The Wii copies it with its own
// operator=; PS2 copies the eight bytes in one ldl/ldr pair (WallManipulator::OnStart).
struct WallData {
    FenceData *mData; // 0x0
    int mStyle;       // 0x4
};

// Wii: WallManipulator, the wall tool. PS2 vtable 0x4B0D30.
class WallManipulator : public RayManipulator {
public:
    // Wii: WallManipulator::WallManipulatorParams. PS2 vtable 0x4B0E10. Filled by
    // PCTTarget::enter_wall_mode; names ours.
    class WallManipulatorParams : public InteractorParams {
    public:
        int mFence;         // 0x14  0 for the plain wall
        int mRemove;        // 0x18
        FenceData *mData;   // 0x1c
        int mStyle;         // 0x20
        int mAvailable;     // 0x24  how many the family can pay for
        UISimulatorSupport::FireMarshall *mFireMarshall; // 0x28

        WallManipulatorParams(); // 0x17AF38
        // mData and mStyle are the Wii's WallData at +0x18 (PS2 +0x1c).
        const WallData &GetWallData() const { return *(const WallData *)&mData; }
    };

    // Wii: WallManipulator::CallbackData. PS2 vtable 0x4B0E28. mSold counts what removing gave
    // back, by style.
    class CallbackData : public Interactor::CallbackData {
    public:
        FenceData **mPicked; // 0xc   state 9: the fence the tool picked up from the lot
        int mCount;          // 0x10  sections being built
        int mArmed;          // 0x14  a line or a room is being drawn; PCTTarget reads its low
                             //       byte as BBHPriceInfo::mToolSet
        eastl::vector<FenceSellCount, eastl::allocator> mSold; // 0x18
        eastl::vector<PatternSellCount, eastl::allocator> mSoldPaper; // 0x28
        eastl::vector<InvStock, eastl::allocator> mSoldFloors; // 0x38

        CallbackData() : mSold(static_cast<const eastl::allocator &>(eastl::allocator())),
                         mSoldPaper(static_cast<const eastl::allocator &>(eastl::allocator())),
                         mSoldFloors(static_cast<const eastl::allocator &>(eastl::allocator())) {}
    };

    EVec3 mAnchor;           // 0x18c
    EVec3 mAnchorDrawPos;    // 0x198  Wii GetAnchorDrawPos
    eastl::vector<FenceSellCount, eastl::allocator> mSold; // 0x1a4  walls taken down
    // The destructor's order (the Wii's, last member first) gives these two their types.
    eastl::vector<PatternSellCount, eastl::allocator> mSoldPaper; // 0x1b4
    eastl::vector<InvStock, eastl::allocator> mSoldFloors;        // 0x1c4
    eastl::vector<EIWallPart *, eastl::allocator> mFadedWalls; // 0x1d4  ClearWallFadeOffList
    EVec3 field_0x1e4;       // 0x1e4  SubmitLine adds it to both ends
    // Wii +0x208. Bit 0x80 picks texgen mode 2; OnStart sets 0x100 for a fence and 0x208 in
    // remove mode, where bit 3 is the sell cursor (Wii IsSellMode).
    u32 mFlags;              // 0x1f0
    int mAvailable;          // 0x1f4  Wii +0x20c; OnStart copies the params' count
    int mSectionCount;       // 0x1f8  Wii +0x210: sections the line or the room changes. Name ours
    int mItemCount;          // 0x1fc  Wii +0x214; OnStart sends 0 as the build item count
    int mFenceId;            // 0x200  Wii +0x218; the fence's id, or 1 for the plain wall
    WallData mWallData;      // 0x204  Wii +0x21c; the params' fence, when it is one
    // +0x14 of the params is the Wii byte +0x238; OnStop removes the wall shader when it's set.
    WallManipulatorParams mParams; // 0x20c
    int mDrawingEnabled;     // 0x238  Wii's GetIsDrawingEnabled returns it
    CWallArray *mUndoWalls;  // 0x23c  FinalizeRoom's own undo buffer. Name ours
    UndoRedoCommand mUndo;   // 0x240
    HelpDialog mHelpDialog;  // 0x258  the destructor's last member (Wii +0x26c)

    // Wii's names.
    static int CalculateAvailableItemCount(int price); // 0x17AF70
    static inline int CalculateAvailableItemCountInline(int price); // OnCommandPressed has it inlined
    void ClearWallFadeOffList();    // 0x166CD8
    int DoesNotConflictWithExistingArchitecture(const CTilePt &tile, int segment); // 0x167FA0
    bool LegalWallTile(const CTilePt &tile, int segment); // 0x1690E8
    int CanChangeTileAdd(const CTilePt &tile, int segment); // 0x17B270
    inline int CanChangeTileAddInline(const CTilePt &tile, int segment); // AddWallAtTile has it inlined
    int CanChangeTileDelete(const CTilePt &tile, int segment); // 0x168370
    bool AddWallAtTile(const CTilePt &tile, TileWalls &walls, int segment); // 0x169300
    // Both return how many sections changed; -1 when none did.
    int HandleAddLine(const CTilePt &start, const CTilePt &end, const int &direction, int side); // 0x168E98
    int HandleDeleteLine(const CTilePt &start, const CTilePt &end, const int &direction, int side); // 0x168818
    bool SubmitLine(const EVec3 &start, const EVec3 &end, int &count, bool apply, bool remove); // 0x167DF0
    int GetWallLineCost(const EVec3 &start, const EVec3 &end, bool &any, bool remove); // 0x167BB8
    int CheckForAffectedWalls(const EVec3 &start, const EVec3 &end); // 0x1695A8
    // Wii's names. The room being drawn changes this many sections; -1 when one side can't be built.
    inline int CountWallsInRoomSelection();
    void ValidateWallSegment();     // 0x166920
    bool PreviewNRooms();           // 0x1694E0
    bool FinalizePlacement();       // 0x165F40
    bool FinalizeWallDel(const EVec3 &start, const EVec3 &end, int &count); // 0x166130
    bool FinalizeRoom();            // 0x166408
    void HandleFinalizeRequest();   // 0x166778
    void CommitTransaction(int state); // 0x165B38
    // The next four are inlined in Update.
    inline void HandleSwapRequest();
    inline void HandleExitRequest();
    void SetAnchorPoint(EVec3 &pos) { mAnchor = pos; }
    void SetAnchorPointDrawPos(EVec3 &pos) { mAnchorDrawPos = pos; }
    // Wii's name, inlined in Update. Two bits: a stick is off centre, and it was not a frame ago.
    void UpdateStickState()
    {
        if (mAxis[0].x != 0.0f || mAxis[0].y != 0.0f) {
            if (mFlags & 0x400)
                mFlags &= ~0x800;
            else
                mFlags |= 0xC00;
        } else {
            mFlags &= ~0xC00;
        }
    }

    void IncrementSellCountForStyle(int style); // 0x17B320
    // CheckForAffectedWalls has it inlined.
    inline void IncrementSellCountForStyleInline(int style);
    void SendBuildItemCountChangeEvent(int count); // 0x169D18
    bool OnUndoButton();            // 0x169E20

    // Wii's names, inlined in PCTTarget::get_interactor_state.
    // An if with two returns, not the expression: SendBuildItemCountChangeEvent has the 1 of its
    // true in a register before the test.
    bool IsAnchored() const
    {
        if (mFlags & 1)
            return true;
        return false;
    }
    // Its own expression, not !IsAnchored(): OnCommandPressed flips the bit before it tests it.
    bool IsFree() const { return !(mFlags & 1); }
    bool IsRoomPreview() const { return ((int)mFlags >> 4) & 1; }
    // Wii's name, inlined in OnStart.
    bool IsSellMode() const { return ((int)mFlags >> 3) & 1; }

    WallManipulator(); // 0x165260
    virtual ~WallManipulator();  // 0x165348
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

    int GetTexGenMode();
    f32 GetWallHeight() const; // three tiles
    f32 GetAffectedWallHeight() const; // 0x17B418  Wii's name: 3
    // Wii's names, inlined in DrawPreviewOnAffectedWalls.
    bool IsDestructMode() const { return ((int)mFlags >> 9) & 1; }
    bool IsFenceMode() const { return ((int)mFlags >> 8) & 1; }
    EVec3 *GetAnchorDrawPos();  // 0x17B400; out of line, so PreDraw calls it
    int GetIsDrawingEnabled() const; // 0x17B3F0  Wii's name
    EVec3 &GetAnchorPos();           // 0x17B3F8  Wii's name
    // Wii's name: the four corners of the room being drawn, from the anchor and the cursor.
    int FillRoomEndpointsArray(EVec3 *points); // 0x166308
    // Wii's name. The shift is a statement of its own: in one expression GCC reads the byte.
    int IsValidWallSegment() const
    {
        int flags = (int)mFlags >> 7;
        return flags & 1;
    }
};

}

#endif
