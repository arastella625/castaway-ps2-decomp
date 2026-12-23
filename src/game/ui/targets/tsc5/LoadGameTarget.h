#ifndef GAME_UI_TARGETS_TSC5_LOADGAMETARGET_H
#define GAME_UI_TARGETS_TSC5_LOADGAMETARGET_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/UIDialog.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/targets/s2c/M2MTarget.h"
#include "game/SimsMemCardWrap.h"

// Wii: LoadGameTarget, SaveGameTarget's counterpart. Fields are Wii's less 0x30.
class LoadGameTarget : public UIObjectBase, public UIDialog, public M2MOwnedObject {
public:
    u32 pad_0x128;
    MemoryDevicePort_t mPort; // 0x12c  Wii 0x15C: where the game is loaded from. Name ours.
    int field_0x134;          // 0x134  Wii 0x164: 5 after a failed load, 6 after a good one
    int field_0x138;          // 0x138  Wii 0x168, a byte there
    int mLoadStep;            // 0x13c  Wii 0x16C: BackgroundPerformLoad's step. Name ours.
    u32 mFlags;               // 0x140  Wii 0x170: bit 1 also reads the options. Name ours.
    u32 pad_0x144[2];
    bool mLoaded;             // 0x14c  Wii 0x176, a byte there: PerformLoad's outcome. Name ours.
    u32 mFilter;              // 0x150  Wii 0x178, the button filter while it loads. Name ours.

    virtual ~LoadGameTarget();
    virtual void Update();
    void BackgroundPerformLoad();                 // 0x2C84C8, Wii's name
    bool PerformLoad();                           // 0x2C79A8
    void BGCall_PerformLoad();                    // 0x2E22F0
    static void BGExec_PerformLoad(void *target); // 0x2E2338, a LoadGameTarget
};

// Wii's name. volatile: the game keeps both stores out of the calls' delay slots.
extern volatile bool g_backgroundLoadInProgress; // 0x49FDEC

#endif
