#ifndef GAME_UI_TARGETS_TSC5_SAVEGAMETARGET_H
#define GAME_UI_TARGETS_TSC5_SAVEGAMETARGET_H

#pragma interface

#include "common/types.h"
#include "game/SimsMemCardWrap.h"
#include "game/simulator/core/UIDialog.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/targets/s2c/M2MTarget.h"

// Wii: SaveGameTarget, the save's state machine: it asks, formats, saves on the background
// thread and reports. M2MTarget owns it through its third base, which is at +0x11C (vtable
// 0x4D3408, the base's own being 0x4D39A8) and whose GetResult gives M2MTarget the outcome. PS2
// vtables 0x4D3458 at +0x84 and 0x4D3428 at 0x88 + 0x90.
class SaveGameTarget : public UIObjectBase, public UIDialog, public M2MOwnedObject {
public:
    M2MTarget *mM2M;          // 0x128  the screen that owns this. Name ours.
    MemoryDevicePort_t mPort; // 0x12c  where the game is saved. Name ours.
    int mState;               // 0x134  the state machine's step. Names ours, to mTimer.
    bool field_0x138;         // 0x138  both callbacks set it
    u32 pad_0x13c;
    u32 mFlags;               // 0x140  bit 4: a "no" ends with result 6, not in state 0x15
    int mResult;              // 0x144  what SimsMemCardWrap::SaveGame returned. Name ours.
    u32 pad_0x148[3];
    int field_0x154;          // 0x154
    u32 pad_0x158[6];
    f32 mTimer;               // 0x170

    virtual ~SaveGameTarget(); // 0x2D64F8
    virtual void Update();     // 0x2D6868
    virtual void Hide();       // 0x2E73C0
    virtual void SelectionCallback(int selection); // 0x2D6660
    virtual void ZeroInputCallback();              // 0x2E7350
    virtual int GetResult();   // 0x2E73E0

    // Wii's names. Each shows one message; devices 0 and 1 are the memory card slots and
    // device 2 the hard disk, which only some messages name.
    void SpawnFormatDecideDialog();   // 0x2D72D0
    void SpawnFormatConfirmDialog();  // 0x2D73D8
    void SpawnFormatCancelDialog();   // 0x2D74D8
    void SpawnFormatFailDialog();     // 0x2D75D8
    void SpawnFormatSuccessDialog();  // 0x2D76B8
    // Wii: NoSpaceType, what the hard disk ran out of.
    enum NoSpaceType { NoSpaceType_Space, NoSpaceType_Folders, NoSpaceType_Files };
    void SpawnNoSpaceDialog(NoSpaceType type); // 0x2D7798
    void SpawnOverwriteDialog();      // 0x2D79B8
    void SpawnSaveConfirmDialog();    // 0x2D7AF8
    void SpawnSavingDialog();         // 0x2D7C38
    void SpawnSaveFailedDialog();     // 0x2D7D40
    void SpawnMemCardRemovedDialog(); // 0x2D7E60
    void SpawnFormattingDialog();     // 0x2E73E8
    void SpawnSaveSucceededDialog();  // 0x2E74A0
    inline void PauseMusic();
    inline void RestoreMusic();
    void BGCall_SaveGame();           // 0x2E7578
    static void BGExec_SaveGame(void *target); // 0x2E75C0, a SaveGameTarget
};

#endif
