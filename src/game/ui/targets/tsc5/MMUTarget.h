#ifndef GAME_UI_TARGETS_TSC5_MMUTARGET_H
#define GAME_UI_TARGETS_TSC5_MMUTARGET_H

#include "common/types.h"

class MMSTarget;

// Wii: MMUTarget, the main menu. Only the functions decompiled so far are declared, as plain
// member functions; the fields sit where a UIObjectBase subclass has them (Wii offsets less
// 0x1C, less 0x20 past the Wii's extra functor).
class MMUTarget {
public:
    u8 pad_0x0[0x8c];
    int mListMode;          // 0x8c  Wii +0xA8: 1 lists neighbourhood files, 2 houses. Name ours.
    u8 pad_0x90[0xc4];
    MMSTarget *mSlideshow;  // 0x154  Wii +0x174, the island map behind the menu. Name ours.

    u16 *GetNGHListItemName(const char *item) const; // 0x2E2910
    u16 *GetLotListItemName(const char *item) const; // 0x2E29C0
    u16 *GetListItemName(const char *item);          // 0x2E28C8
    void OnStartGameComplete(bool success);          // 0x2E2848
    // PS2 drops the Wii's test of +0xB8 and its UIDB branch.
    void LaunchSavedGame();                          // 0x2E28A0
    void LaunchNewGame();                            // 0x2C9B30
    void OnNewGameDialogClose(int selection);        // 0x2E2B70
};

#endif
