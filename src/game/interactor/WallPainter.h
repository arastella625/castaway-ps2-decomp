#ifndef GAME_INTERACTOR_WALLPAINTER_H
#define GAME_INTERACTOR_WALLPAINTER_H

#pragma interface

#include "game/interactor/RayManipulator.h"

class WallTile;

namespace InteractorModule {

// Wii: WallPainter, the wallpaper tool. PS2 vtable 0x4B0E40.
class WallPainter : public RayManipulator {
public:
    // What WallPainterParams +0x18 points to; only the price is known. The name is ours.
    struct PaperInfo {
        int mPrice;          // 0x00
    };

    // Wii: WallPainterParams, what OnStart gets. PS2 vtable 0x4B0F20.
    class WallPainterParams : public InteractorParams {
    public:
        int field_0x14;      // 0x14
        PaperInfo *mPaper;   // 0x18
        int field_0x1c;      // 0x1c
        int mCount;          // 0x20  rolls to start with

        WallPainterParams(); // 0x17B428
    };

    // Wii: WallPainter::CallbackData. PS2 vtable 0x4B0F38.
    class CallbackData : public Interactor::CallbackData {
    public:
        int field_0xc;       // 0x0c
        int field_0x10;      // 0x10
        int field_0x14;      // 0x14
        eastl::vector<PatternSellCount, eastl::allocator> mSold; // 0x18

        CallbackData() : mSold(static_cast<const eastl::allocator &>(eastl::allocator())) {}
    };

    EVec3 mAnchor;           // 0x18c  where the line starts
    u8 pad_0x198[0x18];
    f32 mCursorRotation;     // 0x1b0  AdjustCursorPosition turns the cursor to the visible side
    u32 mFlags;              // 0x1b4
    const WallTile *mTile; // 0x1b8  the paper laid
    int mBudget;             // 0x1bc  rolls left
    u32 pad_0x1c0;
    eastl::vector<PatternSellCount, eastl::allocator> mSold; // 0x1c4  paper taken down
    WallPainterParams mParams; // 0x1d4
    u32 pad_0x1f8[2];
    UndoRedoCommand mUndo;   // 0x200

    // Wii's names.
    static int CalculateAvailableItemCount(int price); // 0x17B808
    void AdjustCursorPosition();    // 0x16A8D8
    bool FinalizePaperForLine();    // 0x16CA90
    bool FinalizeSellPaperForLine(); // 0x16CBD0
    bool SubmitPaperLine(const EVec2 &from, const EVec2 &to, int pattern, int side); // 0x16CCB8
    int calc_paper_price(const eastl::vector<PatternSellCount, eastl::allocator> &sold) const; // 0x17B800
    bool OnUndoButton();            // 0x16D3C0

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
