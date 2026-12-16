#ifndef GAME_INTERACTOR_WALLPAINTER_H
#define GAME_INTERACTOR_WALLPAINTER_H

#pragma interface

#include "common/EASTLVector.h"
#include "game/interactor/RayManipulator.h"

struct CatalogTile;

namespace InteractorModule {

// Wii: PatternSellCount. The fields as PCTTarget::calc_wallpaper_value reads them; names ours.
struct PatternSellCount {
    int mIndex; // 0x0  the wallpaper's place in the wall set
    int mCount; // 0x4
};

// Wii: WallPainter, the wallpaper tool; its constructor calls RayManipulator's. The PS2
// vtable is not placed yet, so only OnStop is declared.
class WallPainter : public RayManipulator {
public:
    // Wii: WallPainter::WallPainterParams. PS2 vtable 0x4B0F20. Filled by
    // PCTTarget::enter_wallpaper_mode; names ours.
    class WallPainterParams : public InteractorParams {
    public:
        int mRemove;        // 0x14
        CatalogTile *mTile; // 0x18
        int mIndex;         // 0x1c
        int mAvailable;     // 0x20  how many the family can pay for

        WallPainterParams(); // 0x17B428
    };

    // Wii: WallPainter::CallbackData.
    class CallbackData : public Interactor::CallbackData {
    public:
        int field_0xc;
        bool mToolSet;      // 0x10
        int mCount;         // 0x14
        eastl::vector<PatternSellCount, eastl::allocator> mSold; // 0x18
        CatalogTile **mPicked; // 0x28  state 9: the wallpaper the tool picked up from the lot
    };

    static int CalculateAvailableItemCount(int price); // 0x17B808

    u8 pad_0x18c[0x28];
    int mFlags;             // 0x1b4  bits: 0 anchored, 4 the whole room (Wii's two below)

    bool IsAnchored() const { return mFlags & 1; }
    bool IsRoomPreview() const { return (mFlags >> 4) & 1; }

    virtual void OnStop(); // 0x16A430, the one that passes "WallPainter::OnStop"
};

}  // namespace InteractorModule

#endif
