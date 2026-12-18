#ifndef GAME_INTERACTOR_WALLMANIPULATOR_H
#define GAME_INTERACTOR_WALLMANIPULATOR_H

#pragma interface

#include "common/EASTLVector.h"
#include "game/interactor/RayManipulator.h"

struct FenceData;

namespace InteractorModule {

// Wii: FenceSellCount. The fields as PCTTarget::calc_wall_value reads them; names ours.
struct FenceSellCount {
    int mStyle; // 0x0  1 is the plain wall, else a FenceData's number
    int mCount; // 0x4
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
        void *mFireMarshall; // 0x28  UISimulatorSupport::FireMarshall

        WallManipulatorParams(); // 0x17AF38
    };

    // Wii: WallManipulator::CallbackData. mSold counts what removing gave back, by style.
    class CallbackData : public Interactor::CallbackData {
    public:
        FenceData **mPicked; // 0xc   state 9: the fence the tool picked up from the lot
        int mCount;         // 0x10  sections being built
        bool mToolSet;      // 0x14  goes to BBHPriceInfo::mToolSet
        eastl::vector<FenceSellCount, eastl::allocator> mSold; // 0x18
    };

    static int CalculateAvailableItemCount(int price); // 0x17AF70

    u8 pad_0x18c[0xc];
    EVec3 mAnchorDrawPos;    // 0x198  Wii GetAnchorDrawPos
    u8 pad_0x1a4[0x4c];
    u32 mFlags;              // 0x1f0  Wii +0x208; bit 0x80 picks texgen mode 2
    u8 pad_0x1f4[0x2c];
    int field_0x220;         // 0x220  Wii byte +0x238; OnStop removes the wall shader when set

    // Wii's names, inlined in PCTTarget::get_interactor_state.
    bool IsAnchored() const { return mFlags & 1; }
    bool IsRoomPreview() const { return ((int)mFlags >> 4) & 1; }

    virtual ~WallManipulator();  // 0x165348, not written yet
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
