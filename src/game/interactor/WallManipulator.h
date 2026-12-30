#ifndef GAME_INTERACTOR_WALLMANIPULATOR_H
#define GAME_INTERACTOR_WALLMANIPULATOR_H

#pragma interface

#include "common/EASTLVector.h"
#include "game/interactor/RayManipulator.h"
#include "game/ui/core/HelpDialog.h"

struct FenceData;
class EIWallPart;

namespace InteractorModule {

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
        void *mFireMarshall; // 0x28  UISimulatorSupport::FireMarshall

        WallManipulatorParams(); // 0x17AF38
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
    u8 pad_0x1e4[0xc];
    u32 mFlags;              // 0x1f0  Wii +0x208; bit 0x80 picks texgen mode 2
    u8 pad_0x1f4[0x18];
    // +0x14 of the params is the Wii byte +0x238; OnStop removes the wall shader when it's set.
    WallManipulatorParams mParams; // 0x20c
    u32 pad_0x238[2];
    UndoRedoCommand mUndo;   // 0x240
    HelpDialog mHelpDialog;  // 0x258  the destructor's last member (Wii +0x26c)

    // Wii's names.
    static int CalculateAvailableItemCount(int price); // 0x17AF70
    void ClearWallFadeOffList();    // 0x166CD8
    bool DoesNotConflictWithExistingArchitecture(const CTilePt &tile, int segment); // 0x167FA0
    bool LegalWallTile(const CTilePt &tile, int segment); // 0x1690E8
    bool CanChangeTileAdd(const CTilePt &tile, int segment); // 0x17B270
    void IncrementSellCountForStyle(int style); // 0x17B320
    void SendBuildItemCountChangeEvent(int count); // 0x169D18
    bool OnUndoButton();            // 0x169E20

    // Wii's names, inlined in PCTTarget::get_interactor_state.
    bool IsAnchored() const { return mFlags & 1; }
    bool IsRoomPreview() const { return ((int)mFlags >> 4) & 1; }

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
    EVec3 *GetAnchorDrawPos();  // 0x17B400; out of line, so PreDraw calls it
};

}

#endif
