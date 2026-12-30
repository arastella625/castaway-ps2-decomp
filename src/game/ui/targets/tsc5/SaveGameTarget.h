#ifndef GAME_UI_TARGETS_TSC5_SAVEGAMETARGET_H
#define GAME_UI_TARGETS_TSC5_SAVEGAMETARGET_H

#pragma interface

#include "common/types.h"
#include "game/animation/QTimer.h"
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
    int mSaveStep;            // 0x13c  PerformSaveGame's step. Name ours.
    u32 mFlags;               // 0x140  bit 4: a "no" ends with result 6, not in state 0x15
    int mResult;              // 0x144  what SimsMemCardWrap::SaveGame returned. Name ours.
    bool field_0x148;         // 0x148  the save went well
    int mSavedChangeHouse;    // 0x14c  _gd.mChangeHouseFlag, put back after the save. Name ours.
    bool mPausedHere;         // 0x150  the save paused the simulator. Name ours.
    bool field_0x154;         // 0x154  the card was formatted
    bool field_0x158;         // 0x158  and that went well
    bool field_0x15c;         // 0x15c  the card was removed while saving
    u32 mFilter;              // 0x160  the button filter while it saves. Name ours.
    int mFrames;              // 0x164  frames the save still waits. Name ours.
    QTimer mSaveTimer;        // 0x168  how long the save has taken. Name ours.
    f32 mTimer;               // 0x170

    SaveGameTarget(M2MTarget *m2m, const MemoryDevicePort_t &port, u32 flags); // 0x2D5DA0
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
    // These three after LoadGameTarget's, the names ours.
    void SpawnCheckingDialog();       // 0x2D6F58
    void SpawnCorruptDialog();        // 0x2D7068
    void SpawnDamagedDialog();        // 0x2D7190
    bool PerformSaveGame();           // 0x2D7F50
    bool CheckDevice();               // 0x2D6C88, name ours
    void SpawnFormattingDialog();     // 0x2E73E8
    void SpawnSaveSucceededDialog();  // 0x2E74A0
    inline void PauseMusic();
    inline void RestoreMusic();
    void BGCall_SaveGame();           // 0x2E7578
    static void BGExec_SaveGame(void *target); // 0x2E75C0, a SaveGameTarget
};

// Wii's name; volatile as LoadGameTarget's g_backgroundLoadInProgress is.
extern volatile bool g_backgroundSaveInProgress; // 0x49FDF0

#endif
