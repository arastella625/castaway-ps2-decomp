#ifndef GAME_UI_TARGETS_TSC5_MMUTARGET_H
#define GAME_UI_TARGETS_TSC5_MMUTARGET_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/UIDialog.h"
#include "game/statemachine/UIObjectBase.h"

class CRDTarget;
class ERFont;
class MMSTarget;

// Wii: MMUTarget, the main menu. PS2 vtable 0x4D38C0: the destructor (0x2C9488) stores it, and
// its slots are the Wii's six in the Wii's order. Wii offsets are 0x1C more up to +0x9C and
// 0x18 to 0x20 more after; only the fields the decompiled functions touch are named.
class MMUTarget : public UIObjectBase {
public:
    int mExists;            // 0x88  Wii +0xA4, a byte; set when the movie asks MMU_exists. Name ours.
    int mListMode;          // 0x8c  Wii +0xA8: 1 lists neighbourhood files, 2 houses. Name ours.
    int field_0x90;         // 0x90
    int field_0x94;         // 0x94
    int field_0x98;         // 0x98
    int mChoice;            // 0x9c  Wii +0xB8, the highlighted button (GetCurrentMainScreenChoice)
    int mPreviousChoice;    // 0xa0  Wii +0xBC
    CRDTarget *mCredits;    // 0xa4  Wii +0xC0, the credits screen button 1 opens. Name ours.
    UIDialog mDialog;       // 0xa8  Wii +0xC4
    ERFont *mFont;          // 0x13c Wii +0x164
    int field_0x140;        // 0x140
    UIObjectBase *mKeyboard; // 0x144 Wii +0x16C, deleted by RemoveKeyboard. Name ours.
    bool field_0x148[3];    // 0x148 Wii +0x170, three coin flips the constructor makes
    MMSTarget *mSlideshow;  // 0x154  Wii +0x174, the island map behind the menu. Name ours.

    MMUTarget();                                                   // 0x2C8660
    virtual ~MMUTarget();                                          // 0x2C9488
    virtual void SetVariable(const char *name, const char *value); // 0x2C9670
    virtual int GetVariable(const char *name);                     // 0x2C9828
    virtual int GetLocalizable(const char *name);                  // 0x2C9980
    virtual void Update();                                         // 0x2E27C0
    virtual void Draw(ERC *rc);                                    // 0x2E2840

    u16 *GetNGHListItemName(const char *item) const; // 0x2E2910
    u16 *GetLotListItemName(const char *item) const; // 0x2E29C0
    u16 *GetListItemName(const char *item);          // 0x2E28C8
    void OnStartGameComplete(bool success);          // 0x2E2848
    // PS2 drops the Wii's test of +0xB8 and its UIDB branch.
    void LaunchSavedGame();                          // 0x2E28A0
    void LaunchNewGame();                            // 0x2C9B30
    // Wii's names. The first clears the new Sim's slots and names it with the defaults.
    void SetupCAS();                                 // 0x2E2710
    inline void SetupCASInline();
    void CreateNewGameDialog();                      // 0x2C9C20
    void OnNewGameDialogClose(int selection);        // 0x2E2B70
    int ShouldShowNewGameDialog();                   // 0x2E2BA8
    // SetVariable's handlers, by its strings: MMU_CANCEL_BUTTON, MMU_SQUARE_BUTTON,
    // MMU_Highlight and K2Y_done. Both key handlers are empty, as on the Wii.
    void OnCancelKeyPressed(const char *name, const char *value); // 0x2E2A90
    void OnSquareKeyPressed(const char *name, const char *value); // 0x2E2A98
    void OnButtonChange(const char *value);          // 0x2E25C0
    void OnButtonSelect(const char *value);          // 0x2E2600
    void RemoveKeyboard();                           // 0x2E2AA8
    // Wii's name. PS2 only tests the choice: 1 for buttons 0 to 2.
    int update_icons();                              // 0x2E2BB0
};

#endif
