#ifndef GAME_UI_TARGETS_TSC5_MMUTARGET_H
#define GAME_UI_TARGETS_TSC5_MMUTARGET_H

#include "common/types.h"

// Wii: MMUTarget, the main menu. Only the functions decompiled so far are declared, as plain
// member functions.
class MMUTarget {
public:
    u16 *GetNGHListItemName(const char *item) const;
    u16 *GetLotListItemName(const char *item) const;
};

#endif
