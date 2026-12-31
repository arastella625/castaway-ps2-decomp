#ifndef GAME_INTERACTOR_WALLPAINTER_H
#define GAME_INTERACTOR_WALLPAINTER_H

#pragma interface

#include "common/EASTLVector.h"
#include "game/interactor/RayManipulator.h"

struct CatalogTile;
class WallTile;

namespace InteractorModule {

// Wii: WallPainter, the wallpaper tool; its constructor calls RayManipulator's. PS2 vtable
// 0x4B0E40.
class WallPainter : public RayManipulator {
public:
    // What the params' tile is read as: the price and the shader. The name is ours.
    struct PaperInfo {
        int mPrice;    // 0x00
        u32 pad_0x4;
        u32 mShaderId; // 0x08  OnStart adds it to the tool's resources
    };

    // Wii: WallPainter::WallPainterParams. PS2 vtable 0x4B0F20. Filled by
    // PCTTarget::enter_wallpaper_mode; names ours.
    class WallPainterParams : public InteractorParams {
    public:
        int mRemove;        // 0x14
        CatalogTile *mTile; // 0x18  OnStart reads the price from its first word
        int mIndex;         // 0x1c
        int mAvailable;     // 0x20  how many the family can pay for: the rolls to start with

        WallPainterParams(); // 0x17B428
    };

    // Wii: WallPainter::CallbackData. PS2 vtable 0x4B0F38.
    class CallbackData : public Interactor::CallbackData {
    public:
        int field_0xc;      // 0x0c
        int mArmed;         // 0x10  a line is being drawn; PCTTarget reads its low byte as BBHPriceInfo::mToolSet
        int mCount;         // 0x14
        eastl::vector<PatternSellCount, eastl::allocator> mSold; // 0x18
        CatalogTile **mPicked; // 0x28  state 9: the wallpaper the tool picked up from the lot

        CallbackData() : mSold(static_cast<const eastl::allocator &>(eastl::allocator())) {}
    };

    EVec3 mAnchor;           // 0x18c  where the line starts
    EVec3 mAnchorDrawPos;    // 0x198  Wii's GetAnchorDrawPos returns it
    EVec3 mHoldPos;          // 0x1a4  SaveInHoldPos keeps the line's start here. Name ours
    f32 mCursorRotation;     // 0x1b0  AdjustCursorPosition turns the cursor to the visible side
    u32 mFlags;              // 0x1b4  bits: 0 anchored, 4 the whole room (Wii's two below)
    const WallTile *mTile;   // 0x1b8  the paper laid
    int mBudget;             // 0x1bc  rolls left
    int mWallCount;          // 0x1c0  Wii +0x1D8: walls in the room that don't have the paper yet. Name ours
    eastl::vector<PatternSellCount, eastl::allocator> mSold; // 0x1c4  paper taken down
    WallPainterParams mParams; // 0x1d4
    int mAnchorDrawingOn;    // 0x1f8  Wii's GetIsAnchorDrawingOn returns it
    int mValid;              // 0x1fc  Wii +0x211, a byte: a line can start here (OnCommandPressed). Name ours
    UndoRedoCommand mUndo;   // 0x200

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
    bool IsSellMode() const { return ((int)mFlags >> 3) & 1; }

    // Wii's names.
    static int CalculateAvailableItemCount(int price); // 0x17B808
    void AdjustCursorPosition();    // 0x16A8D8
    void HandleFinalizeRequest();   // 0x16A7B8
    void CommitTransaction(int state); // 0x16A570
    void SendBuildItemCountChangeEvent(int count); // 0x16D2C8
    void SaveInHoldPos(const EVec3 &pos); // 0x17B750
    void RestoreFromHoldPos(EVec3 &pos);  // 0x17B790
    // The next five are inlined in Update.
    inline void HandleSwapRequest();
    inline void HandleExitRequest();
    void SetAnchorPoint(EVec3 &pos) { mAnchor = pos; }
    void SetAnchorPointDrawPos(EVec3 &pos) { mAnchorDrawPos = pos; }
    // Wii's name, inlined in Update. Two bits: a stick is off centre, and it was not a frame ago.
    void UpdateStickState()
    {
        if (mAxis[0].x != 0.0f || mAxis[0].y != 0.0f) {
            if (mFlags & 0x100)
                mFlags &= ~0x200;
            else
                mFlags |= 0x300;
        } else {
            mFlags &= ~0x300;
        }
    }

    bool FinalizePaperForLine();    // 0x16CA90
    bool FinalizeSellPaperForLine(); // 0x16CBD0
    void CountWallsInRoomSelection(); // 0x16BE20
    void ValidateWallSegment();     // 0x16AA38
    bool FinalizePaperForRoom();    // 0x16C450
    bool SubmitPaperLine(const EVec2 &from, const EVec2 &to, int pattern, int side); // 0x16CCB8
    int calc_paper_price(const eastl::vector<PatternSellCount, eastl::allocator> &sold) const; // 0x17B800
    bool OnUndoButton();            // 0x16D3C0

    // Wii's names, for the visualizer. Out of line on PS2 too.
    u32 GetShaderID();               // 0x17B708
    int GetIsAnchorDrawingOn() const; // 0x17B718
    EVec3 &GetAnchorPos();           // 0x17B720
    EVec3 &GetAnchorDrawPos();       // 0x17B728
    f32 GetPaperToolHeight() const;  // 0x17B730
    f32 GetWallHeight() const;       // 0x17B740
    // Wii's name. The shift is a statement of its own: in one expression GCC reads the byte.
    int IsValidWallSegment() const
    {
        int flags = (int)mFlags >> 7;
        return flags & 1;
    }
    f32 GetCursorRotationAdjustment() const { return mCursorRotation; }

    WallPainter(); // 0x169F90
    virtual ~WallPainter();  // 0x17B458
    virtual void OnCreate();
    virtual void OnDestroy();
    virtual void OnStart(const InteractorParams *params); // 0x16A028
    virtual void OnStop(); // 0x16A430, the one that passes "WallPainter::OnStop"
    virtual void Update(float seconds); // 0x16B0C8
    virtual void OnCommandPressed(InteractorInputManager::InteractorCommand command, float value);
    virtual void OnCommandReleased(InteractorInputManager::InteractorCommand command);
    virtual void OnCommandUpdate(InteractorInputManager::InteractorCommand command, float value);
    virtual void PreDraw(InteractorVisualizer &visualizer); // 0x17B670
    virtual void Draw(InteractorVisualizer &visualizer); // 0x17B6E0
};

}  // namespace InteractorModule

#endif
