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
    M2MTarget *mM2M;          // 0x128  Wii 0x158: the screen that owns this. Name ours.
    MemoryDevicePort_t mPort; // 0x12c  Wii 0x15C: where the game is loaded from. Name ours.
    // 0x134  Wii 0x164, the state machine's step. Name ours. 0 checks the card, 1 the save, 2
    // asks, 3 and 4 load, 5 and 6 are a failed and a good load, 7 a removed card.
    int mState;
    bool field_0x138;         // 0x138  Wii 0x168: the state's work is due
    int mLoadStep;            // 0x13c  Wii 0x16C: BackgroundPerformLoad's step. Name ours.
    u32 mFlags;               // 0x140  Wii 0x170: bit 1 also reads the options. Name ours.
    int field_0x144;          // 0x144
    bool mConfirmed;          // 0x148  the player said yes. Name ours.
    bool mLoaded;             // 0x14c  Wii 0x176, a byte there: PerformLoad's outcome. Name ours.
    u32 mFilter;              // 0x150  Wii 0x178, the button filter while it loads. Name ours.
    f32 mTimer;               // 0x154  how long the checking message stays. Name ours.

    LoadGameTarget(M2MTarget *m2m, const MemoryDevicePort_t &port, u32 flags); // 0x2C6CE8
    virtual ~LoadGameTarget();                     // 0x2C7420
    virtual void Update();                         // 0x2C7588
    virtual void SelectionCallback(int selection); // 0x2E2108
    virtual void ZeroInputCallback();              // 0x2E21B0
    virtual int GetResult();                       // 0x2E2210
    // One message each, after SaveGameTarget's; the names are ours.
    void SpawnCheckingDialog(int);    // 0x2C7AE0, called with a 0 it ignores
    void SpawnDamagedDialog();        // 0x2C7BF8
    void SpawnCorruptDialog();        // 0x2C7D18
    void SpawnWrongSavedGameDialog(); // 0x2C7E38
    void SpawnNoSavedGameDialog();    // 0x2C7F58
    void SpawnLoadConfirmDialog();    // 0x2C8078
    void SpawnLoadingDialog();        // 0x2C81B8
    void SpawnLoadFailedDialog();     // 0x2C82C0
    void SpawnMemCardRemovedDialog(); // 0x2C83E0
    void SpawnLoadSucceededDialog();  // 0x2E2218
    bool CheckSavedGame();            // 0x2C77E0, name ours
    void BackgroundPerformLoad();                 // 0x2C84C8, Wii's name
    bool PerformLoad();                           // 0x2C79A8
    void BGCall_PerformLoad();                    // 0x2E22F0
    static void BGExec_PerformLoad(void *target); // 0x2E2338, a LoadGameTarget
};

// Wii's name. volatile: the game keeps both stores out of the calls' delay slots.
extern volatile bool g_backgroundLoadInProgress; // 0x49FDEC

#endif
