#ifndef GAME_UI_TARGETS_TSC5_SVQTARGET_H
#define GAME_UI_TARGETS_TSC5_SVQTARGET_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/UIDialog.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: SVQTarget, the save-and-quit screen. PS2 vtable 0x4D3388: the destructor stores it;
// Draw is UIObjectBase's, and the other slots are the Wii's names in its order. The fields
// are only the ones the functions decompiled so far touch.
class SVQTarget : public UIObjectBase {
public:
    int mExists; // 0x88  set once the movie asks SVQ_exists; the name is ours
    int mMode;    // 0x8c  Wii +0xA8, the constructor's SVQMode; 1 opens on dialog state 2
    int mDialogState; // 0x90  Wii +0xAC, the SQVDialogState shown; 4 once quitting is confirmed
    u32 mFilter;  // 0x94  Wii +0xB0, a button filter id the destructor pops. Name ours.
    u32 mDialogId; // 0x98  Wii +0xB4, a hash SpawnDialogsBegin stores per mode. Name ours.
    UIDialog mDialog; // 0x9c  Wii +0xB8

    enum SVQMode { }; // Wii's name
    SVQTarget(SVQMode mode); // 0x2DA520
    virtual ~SVQTarget(); // 0x2DAAC8
    virtual int GetVariable(const char *name); // a char *
    virtual int GetLocalizable(const char *name); // 0x2E7F38
    virtual void SetVariable(const char *a, const char *b);
    virtual void Update();

    // Wii's names; GetWantToSaveString fills the first dialog.
    void Setup_MainMenuPetPlazaDialog(); // 0x2DAE18
    void GetWantToSaveString();          // 0x2DAF70
    void Setup_NeighborhoodDialog();     // 0x2DB0F0
    void Setup_QuitConfirmDialog();      // 0x2DB248
    void Setup_DeathQuitConfirmDialog(); // 0x2DB3A8
    // Wii's SQVDialogState is an int here.
    void SpawnSaveQuitDialogBox(int state); // 0x2DAC28

    // Dialog callbacks: the dialogs get them as member-function pointers, whose constants
    // ({0, -1, function}) sit beside the dialogs' strings at 0x4D2A50 and on. The Wii names
    // fit the bodies one for one; OnSaveGameComplete is called directly.
    void OnCancelDialog();                             // 0x2E8130
    void OnSaveQuitDialogClose(int selection);         // 0x2E8180
    void OnPetPlazaQuitDialogClose(int selection);     // 0x2E8230
    void OnNeighborhoodDialogClose(int selection);     // 0x2E8288
    void OnQuitConfirmDialogClose(int selection);      // 0x2E82E8
    void OnDeathQuitConfirmDialogClose(int selection); // 0x2E8330
    void OnSaveGameComplete(bool success);             // 0x2E8358

    // Inline on PS2: Shutdown is the Wii's SetFlowRequest(0x1A), SpawnDialogsBegin opens the
    // first dialog for the mode. A switch, not the Wii's `if (mMode != 1)`: PS2 tests 0
    // first and then 1, with 0 and any other mode sharing one arm (OnSaveGameComplete).
    void Shutdown() { StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x1A); }
#ifdef UI_DEFINES_INLINE_COPIES // UIInlineCopies.cpp has the out-of-line copy
    void SpawnDialogsBegin(); // 0x2E8050
#else
    inline void SpawnDialogsBegin(); // out of line for the constructor
#endif
};

#endif
